// “有新版”在 Windows 上（app/fresh_do.h）：系统自带的 WinHTTP 取文件，默认的浏览器开网页。carry_win.inc 引入
#include "app/fresh.h"
#include "app/fresh_do.h"
#include <winhttp.h>
static void freshPull(const std::string &url,void(^then)(const void*,size_t,const char*)){
 const DWORD t0=GetTickCount();std::wstring u(url.begin(),url.end());URL_COMPONENTS p{sizeof p};wchar_t host[256]=L"",path[1024]=L"";p.lpszHostName=host;p.dwHostNameLength=256;p.lpszUrlPath=path;p.dwUrlPathLength=1024;
 std::string body;char why[80]="";HINTERNET s=0,c=0,r=0;auto bad=[&](const char *at){snprintf(why,sizeof why,"%s %lu",at,(unsigned long)GetLastError());return false;};
 const bool ok=[&]{
  if(!WinHttpCrackUrl(u.c_str(),0,0,&p))return bad("网址不对");const bool safe=p.nScheme==INTERNET_SCHEME_HTTPS;if(!safe&&std::wstring(host)!=L"127.0.0.1"){SetLastError(0);return bad("不是 https");}      // 走查才会给本机的 http
  if(!(s=WinHttpOpen(L"" FRESH_AGENT,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)))return bad("开不了");const int ms=FRESH_WAIT*1000;WinHttpSetTimeouts(s,ms,ms,ms,ms);
  if(!(c=WinHttpConnect(s,host,p.nPort,0))||!(r=WinHttpOpenRequest(c,L"GET",path,0,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,safe?WINHTTP_FLAG_SECURE:0)))return bad("开不了");
  DWORD off=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;WinHttpSetOption(r,WINHTTP_OPTION_DISABLE_FEATURE,&off,sizeof off);
  if(!WinHttpSendRequest(r,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(r,0))return bad("连不上");
  DWORD k=0,z=sizeof k;WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&k,&z,WINHTTP_NO_HEADER_INDEX);if(k!=200){snprintf(why,sizeof why,"回的是 %lu",(unsigned long)k);return false;}
  char b[4096];for(DWORD n=0;;){if(!WinHttpReadData(r,b,sizeof b,&n))return bad("读到一半断了");if(!n)break;body.append(b,n);if(body.size()>FRESH_BYTES){strcpy(why,"太大");return false;}if(GetTickCount()-t0>DWORD(ms))break;}
  if(GetTickCount()-t0>DWORD(ms)){strcpy(why,"太慢");return false;}return true;}();
 for(HINTERNET h:{r,c,s})if(h)WinHttpCloseHandle(h);if(ok)then(body.data(),body.size(),NULL);else then(NULL,0,why);
}
void fresh_get(const char *url,void(^then)(const void*,size_t,const char*)){const std::string u=url;dispatch_async(dispatch_get_global_queue(0,0),^{freshPull(u,then);});}
bool fresh_open(const char *url){const std::string u=url;return (INT_PTR)ShellExecuteW(0,L"open",std::wstring(u.begin(),u.end()).c_str(),0,0,SW_SHOWNORMAL)>32;}
