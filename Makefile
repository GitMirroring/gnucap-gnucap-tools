GNUCAP_CONF = $(shell which gnucap-conf$(SUFFIX))
PACKAGE_NAME = gnucap-alt

include Make.override

ifneq ($(GNUCAP_CONF),)
    CXX = $(shell $(GNUCAP_CONF) --cxx)
    GNUCAP_CPPFLAGS = $(shell $(GNUCAP_CONF) --cppflags) -DADD_VERSION -DPIC
    GNUCAP_CXXFLAGS = $(shell $(GNUCAP_CONF) --cxxflags)
	 GNUCAP_PKGLIBDIR   = $(shell $(GNUCAP_CONF) --pkglibdir)
	 GNUCAP_LDFLAGS = $(shell $(GNUCAP_CONF) --ldflags)
	 GNUCAP_LIBS = $(shell $(GNUCAP_CONF) --libs)
#	 GNUCAP_PKGLIBS = $(shell $(GNUCAP_CONF) --pkglibs)
# TODO complete gnucap-conf
	 GNUCAP_PREFIX   = $(shell $(GNUCAP_CONF) --exec-prefix)# BUG, should be prefix!
	 GNUCAP_DOCDIR = $(GNUCAP_PREFIX)/share/doc
	 GNUCAP_CPPFLAGS+= -DGNUCAP_PLUGPATH=\"$(shell $(GNUCAP_CONF) --pkglibdir)\"
	 GNUCAP_SYSCONFDIR = $(shell $(GNUCAP_CONF) --sysconfdir)
else
    $(info no gnucap-conf, this will not work.)
    $(info please install gnucap...)
endif

GNUCAP_CPPFLAGS+= -DDEFAULT_SYSTEMSTARTPATH=\"${GNUCAP_SYSCONFDIR}\"
GNUCAP_CPPFLAGS+= -DUSERSTARTFILE=\"gnucap_rc\"
GNUCAP_CPPFLAGS+= -DUSERSTARTPATH=\".\"
GNUCAP_CPPFLAGS+= -DDEFAULT_PLUGINS=\"gnucap-default-plugins.so\"
GNUCAP_CPPFLAGS+= -DDEFAULT_LANGUAGE=\"acs\"

GNUCAP_CPPFLAGS+= -DHAVE_LIBREADLINE

MODULES = \
	c_include.so \
	c_uninst.so \
	c_vpp.so \
	c_history.so \
	tab_completion.so

EXECUTABLES = gncp
CLEANFILES = ${MODULES} ${EXECUTABLES}

all: ${EXECUTABLES} ${MODULES}

LIBS = ${GNUCAP_LIBS} -lreadline

%.o: %.cc
	$(CXX) $(CXXFLAGS) $(GNUCAP_CXXFLAGS) $(CPPFLAGS) $(GNUCAP_CPPFLAGS) -fPIC -shared -c -o $@ $<

main.o: main.cc config.h
	$(CXX) $(CXXFLAGS) $(GNUCAP_CXXFLAGS) $(CPPFLAGS) -DHAVE_CONFIG $(GNUCAP_CPPFLAGS) -c -o $@ $<

# hack: pull in modified lang_verilog
c_vpp.so: c_vpp.o lang_verilog.o
	$(CXX) $(LDFLAGS) -shared -o $@ $+ ${GNUCAP_PKGLIBS}

%.so: %.o
	$(CXX) $(LDFLAGS) -shared -o $@ $< ${GNUCAP_PKGLIBS}

gncp: main.o config.o
	$(CXX) $(CXXFLAGS) $(GNUCAP_CXXFLAGS) $(CPPFLAGS) $(GNUCAP_CPPFLAGS) -o $@ $+ $(GNUCAP_LDFLAGS) $(LIBS)

EXAMPLES =

install: $(EXECUTABLES) $(MODULES) $(EXAMPLES) README
	-install -d $(DESTDIR)$(GNUCAP_PKGLIBDIR)/gncp
	install $(MODULES) $(DESTDIR)$(GNUCAP_PKGLIBDIR)/gncp

	-install -d $(DESTDIR)$(GNUCAP_PREFIX)/bin
	install $(EXECUTABLES) $(DESTDIR)$(GNUCAP_PREFIX)/bin

	-install -d $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)
	install README $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)

	-install -d $(DESTDIR)$(GNUCAP_SYSCONFDIR)
	install gncp.rc $(DESTDIR)$(GNUCAP_SYSCONFDIR)

	#-install -d $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)/examples
	#install $(EXAMPLES) $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)/examples

uninstall :
	(cd $(DESTDIR)$(GNUCAP_PKGLIBDIR) ; rm $(MODULES))

clean :
	rm -f $(CLEANFILES)
	rm -f *.o *~

check: all
	$(MAKE) $@ -C tests

distclean: clean
	rm Make.override

Make.override:
	[ -e $@ ] || echo "# here you may override settings" > $@
