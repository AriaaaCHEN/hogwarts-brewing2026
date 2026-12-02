#include "arkclient.h"

#include <QThread>
#include <QTimer>
#include <QPointer>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <winhttp.h>

#include <string>

namespace
{

/*
 * 为什么不用 QSslSocket：
 * 方舟的网关现在会直接 RST 掉 Qt/OpenSSL 发起的 TLS 握手（TCP 能连上，
 * 但 ClientHello 一发出去 ~100ms 就被断开），而 Windows 自带的 TLS 栈
 * （curl、WinHTTP 用的都是它）可以正常握手。所以这里改用 WinHTTP，
 * 顺带也不再需要随程序分发 libssl / libcrypto。
 */

struct WinHttpHandle
{
    HINTERNET handle = nullptr;

    explicit WinHttpHandle(HINTERNET h = nullptr) : handle(h) {}
    ~WinHttpHandle()
    {
        if (handle) {
            WinHttpCloseHandle(handle);
        }
    }

    WinHttpHandle(const WinHttpHandle &) = delete;
    WinHttpHandle &operator=(const WinHttpHandle &) = delete;

    bool valid() const { return handle != nullptr; }
};

struct WinHttpResult
{
    bool ok = false;
    QByteArray body;
    QString error;
};

QString winErrorText(const QString &stage)
{
    return QStringLiteral("%1（Windows 错误码 %2）")
        .arg(stage)
        .arg(static_cast<int>(GetLastError()));
}

WinHttpResult performRequest(const QUrl &url,
                             const QByteArray &jsonBody,
                             const QString &bearerToken,
                             int timeoutMs)
{
    WinHttpResult result;

    const int port = url.port(443);
    const std::wstring host = url.host().toStdWString();

    QString path = url.path(QUrl::FullyEncoded);
    if (path.isEmpty()) {
        path = QStringLiteral("/");
    }

    const QString query = url.query(QUrl::FullyEncoded);
    if (!query.isEmpty()) {
        path += QLatin1Char('?') + query;
    }

    const std::wstring target = path.toStdWString();

    // NO_PROXY：直连，避免系统代理把请求带偏。
    WinHttpHandle session(WinHttpOpen(L"hogwarts-brewing/1.0",
                                      WINHTTP_ACCESS_TYPE_NO_PROXY,
                                      WINHTTP_NO_PROXY_NAME,
                                      WINHTTP_NO_PROXY_BYPASS,
                                      0));

    if (!session.valid()) {
        result.error = winErrorText(QStringLiteral("无法初始化网络会话"));
        return result;
    }

    DWORD timeout = static_cast<DWORD>(timeoutMs > 0 ? timeoutMs : 30000);
    WinHttpSetOption(session.handle, WINHTTP_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(session.handle, WINHTTP_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(session.handle, WINHTTP_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));

    WinHttpHandle connection(WinHttpConnect(session.handle,
                                            host.c_str(),
                                            static_cast<INTERNET_PORT>(port),
                                            0));

    if (!connection.valid()) {
        result.error = winErrorText(QStringLiteral("无法连接到服务器"));
        return result;
    }

    WinHttpHandle request(WinHttpOpenRequest(connection.handle,
                                             L"POST",
                                             target.c_str(),
                                             nullptr,
                                             WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             WINHTTP_FLAG_SECURE));

    if (!request.valid()) {
        result.error = winErrorText(QStringLiteral("无法创建 HTTPS 请求"));
        return result;
    }

    DWORD redirectPolicy = WINHTTP_DISABLE_REDIRECTS;
    WinHttpSetOption(request.handle,
                     WINHTTP_OPTION_DISABLE_FEATURE,
                     &redirectPolicy,
                     sizeof(redirectPolicy));

    const std::wstring headers =
        L"Content-Type: application/json\r\n"
        L"Accept: application/json\r\n"
        L"Authorization: Bearer " + bearerToken.toStdWString() + L"\r\n";

    if (!WinHttpSendRequest(request.handle,
                            headers.c_str(),
                            static_cast<DWORD>(-1),
                            const_cast<char *>(jsonBody.constData()),
                            static_cast<DWORD>(jsonBody.size()),
                            static_cast<DWORD>(jsonBody.size()),
                            0)) {
        result.error = winErrorText(QStringLiteral("发送请求失败"));
        return result;
    }

    if (!WinHttpReceiveResponse(request.handle, nullptr)) {
        result.error = winErrorText(QStringLiteral("读取响应失败"));
        return result;
    }

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);

    WinHttpQueryHeaders(request.handle,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &statusCode,
                        &statusSize,
                        WINHTTP_NO_HEADER_INDEX);

    QByteArray body;
    char buffer[4096];
    DWORD readSize = 0;

    while (true) {
        if (!WinHttpReadData(request.handle, buffer, sizeof(buffer), &readSize)) {
            // 读取失败不能当成正常结束，否则会把截断的内容交给上层解析
            result.error = winErrorText(QStringLiteral("读取响应内容失败"));
            return result;
        }
        if (readSize == 0) break; // 正常读完
        body.append(buffer, static_cast<int>(readSize));
    }

    if (statusCode < 200 || statusCode >= 300) {
        const QString bodyText = QString::fromUtf8(body.left(1000)).trimmed();

        result.error = QStringLiteral("HTTP 请求失败，状态码 %1").arg(statusCode);
        if (!bodyText.isEmpty()) {
            result.error += QStringLiteral("：") + bodyText;
        }
        return result;
    }

    result.ok = true;
    result.body = body;
    return result;
}

} // namespace

// 每次请求一个独立对象，回调只在主线程执行。
class ArkRequest : public QObject
{
public:
    using Callback = ArkHttpClient::Callback;

    ArkRequest(QObject *parent,
               const QUrl &url,
               const QByteArray &jsonBody,
               const QString &bearerToken,
               int timeoutMs,
               Callback callback)
        : QObject(parent),
        m_url(url),
        m_jsonBody(jsonBody),
        m_bearerToken(bearerToken),
        m_timeoutMs(timeoutMs),
        m_callback(std::move(callback))
    {
    }

    void start()
    {
        if (!m_url.isValid()
            || m_url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0
            || m_url.host().isEmpty()) {
            finish(false, QByteArray(), QStringLiteral("请求地址无效，必须使用有效的 HTTPS URL"));
            return;
        }

        if (m_bearerToken.contains('\r') || m_bearerToken.contains('\n')) {
            finish(false, QByteArray(), QStringLiteral("API Key 格式无效"));
            return;
        }

        // 兜底超时：WinHTTP 自己的超时之外再加一道保险。
        m_timer = new QTimer(this);
        m_timer->setSingleShot(true);

        connect(m_timer, &QTimer::timeout, this, [this]() {
            finish(false, QByteArray(), QStringLiteral("请求超时"));
        });

        m_timer->start(m_timeoutMs > 0 ? m_timeoutMs + 2000 : 32000);

        // 网络请求放到工作线程，界面不会卡住。
        const QUrl url = m_url;
        const QByteArray body = m_jsonBody;
        const QString token = m_bearerToken;
        const int timeoutMs = m_timeoutMs;

        QPointer<ArkRequest> guard(this);

        QThread *thread = QThread::create([guard, url, body, token, timeoutMs]() {
            const WinHttpResult r = performRequest(url, body, token, timeoutMs);

            if (!guard) {
                return;
            }

            QMetaObject::invokeMethod(guard.data(),
                                      [guard, r]() {
                                          if (guard) {
                                              guard->finish(r.ok, r.body, r.error);
                                          }
                                      },
                                      Qt::QueuedConnection);
        });

        // 线程自己也要释放：finished 时删掉 QThread 对象本身，
        // 同时照旧删掉 ArkRequest，避免每次请求遗留一个线程对象
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        connect(thread, &QThread::finished, this, &QObject::deleteLater);
        thread->start();
    }

    void finish(bool ok, const QByteArray &body, const QString &error)
    {
        if (m_done) {
            return;
        }

        m_done = true;

        if (m_timer) {
            m_timer->stop();
            m_timer->deleteLater();
            m_timer = nullptr;
        }

        Callback callback = std::move(m_callback);
        m_callback = nullptr;

        if (callback) {
            callback(ok, body, error);
        }
    }

private:
    QUrl m_url;
    QByteArray m_jsonBody;
    QString m_bearerToken;
    int m_timeoutMs = 30000;

    QTimer *m_timer = nullptr;
    Callback m_callback;
    bool m_done = false;
};

ArkHttpClient::ArkHttpClient(QObject *parent)
    : QObject(parent)
{
}

void ArkHttpClient::post(const QUrl &url,
                         const QByteArray &jsonBody,
                         const QString &bearerToken,
                         int timeoutMs,
                         Callback callback)
{
    ArkRequest *request = new ArkRequest(this,
                                         url,
                                         jsonBody,
                                         bearerToken,
                                         timeoutMs,
                                         std::move(callback));

    request->start();
}
