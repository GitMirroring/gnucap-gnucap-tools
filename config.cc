#include <io_trace.h>
#include <libgen.h> // basename
#include <l_lib.h>

char const* systemstartfile(char const* x)
{
	static char buf[512];
	x = basename((char*) x);

	sprintf(buf, "%s.rc", x);
	trace1("systemstartfile", buf);
	return buf;
}

char const* systemstartpath()
{
	if(const char* x=getenv("GNUCAP_SYSCONFDIR")){
		trace1("systemstartpath from env", x);
		return x;
	}else{
		trace1("systemstartpath default", DEFAULT_SYSTEMSTARTPATH);
		return DEFAULT_SYSTEMSTARTPATH;
	}
}
