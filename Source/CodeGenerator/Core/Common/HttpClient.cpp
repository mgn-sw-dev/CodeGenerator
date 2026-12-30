#include <CodeGenerator/Core/Common/HttpClient.h>
#include <stdexcept>
#ifdef _WIN32
#	include <memory>
#	include <type_traits>
#	include <vector>
#	include <windows.h>
#	include <winhttp.h>
#endif

using namespace std;

namespace CodeGenerator::Core::Common
{
#ifdef _WIN32
	/** Closes a handle of WinHTTP. */
	struct HttpHandleCloser
	{
		void operator () (HINTERNET handle) const
		{
			WinHttpCloseHandle(handle);
		}
	};
	using HttpHandle = unique_ptr<remove_pointer_t<HINTERNET>, HttpHandleCloser>;

	/** For every step of a request: connect, send, receive. */
	static constexpr int Timeout_ms = 10000;

	/** @throw runtime_error with the error code of Windows if @p isSuccessful is false. */
	static void checkResult(bool isSuccessful, const string & url)
	{
		if (!isSuccessful)
		{
			const DWORD errorCode = GetLastError();
			string reason;
			switch (errorCode)
			{
			case ERROR_WINHTTP_CANNOT_CONNECT:
			case ERROR_WINHTTP_CONNECTION_ERROR:
				reason = "no connection to the server";
				break;
			case ERROR_WINHTTP_INVALID_URL:
			case ERROR_WINHTTP_UNRECOGNIZED_SCHEME:
				reason = "invalid url";
				break;
			case ERROR_WINHTTP_NAME_NOT_RESOLVED:
				reason = "server not found, is there an internet connection?";
				break;
			case ERROR_WINHTTP_SECURE_FAILURE:
				reason = "the certificate of the server is not valid";
				break;
			case ERROR_WINHTTP_TIMEOUT:
				reason = "the server does not answer";
				break;
			default:
				reason = "error of Windows";
				break;
			}
			throw runtime_error("HttpClient::get: '" + url + "' cannot be loaded: " + reason + " (" + to_string(errorCode) + ")");
		}
	}

	/** @throw runtime_error if @p text is no utf-8. */
	static wstring toWideString(const string & text)
	{
		const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
		checkResult(size > 0, text);
		wstring result(static_cast<size_t>(size), L'\0');
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), result.data(), size);
		return result;
	}

	string HttpClient::get(const string & url)
	{
		const wstring wideUrl = toWideString(url);
		URL_COMPONENTS components = {};
		components.dwStructSize = sizeof(components);
		// The length -1 requests a pointer into the url.
		components.dwHostNameLength = static_cast<DWORD>(-1);
		components.dwUrlPathLength = static_cast<DWORD>(-1);
		components.dwExtraInfoLength = static_cast<DWORD>(-1);
		checkResult(WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &components), url);
		const wstring host(components.lpszHostName, components.dwHostNameLength);
		wstring path(components.lpszUrlPath, components.dwUrlPathLength);
		path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
		DWORD flags = 0;
		if (components.nScheme == INTERNET_SCHEME_HTTPS)
		{
			flags = WINHTTP_FLAG_SECURE;
		}

		const HttpHandle session(WinHttpOpen(L"CodeGenerator", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
			WINHTTP_NO_PROXY_BYPASS, 0));
		checkResult(session != nullptr, url);
		checkResult(WinHttpSetTimeouts(session.get(), Timeout_ms, Timeout_ms, Timeout_ms, Timeout_ms), url);
		const HttpHandle connection(WinHttpConnect(session.get(), host.c_str(), components.nPort, 0));
		checkResult(connection != nullptr, url);
		const HttpHandle request(WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
			WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
		checkResult(request != nullptr, url);
		checkResult(WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0), url);
		checkResult(WinHttpReceiveResponse(request.get(), nullptr), url);

		DWORD status = 0;
		DWORD statusSize = sizeof(status);
		checkResult(WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
			&status, &statusSize, WINHTTP_NO_HEADER_INDEX), url);
		if (status != HTTP_STATUS_OK)
		{
			throw runtime_error("HttpClient::get: '" + url + "' cannot be loaded: the server answers with status " + to_string(status));
		}

		string result;
		DWORD availableSize = 0;
		do
		{
			checkResult(WinHttpQueryDataAvailable(request.get(), &availableSize), url);
			if (availableSize > 0)
			{
				vector<char> buffer(availableSize);
				DWORD readSize = 0;
				checkResult(WinHttpReadData(request.get(), buffer.data(), availableSize, &readSize), url);
				result.append(buffer.data(), readSize);
			}
		}
		while (availableSize > 0);
		return result;
	}
#else
	string HttpClient::get(const string & url)
	{
		throw runtime_error("HttpClient::get: '" + url + "' cannot be loaded: only supported on Windows");
	}
#endif

}
