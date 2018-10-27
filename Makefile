GNUCAP_CONF = $(shell which gnucap-conf$(SUFFIX))
PACKAGE_NAME = gnucap-make

include Make.override

ifneq ($(GNUCAP_CONF),)
    CXX = $(shell $(GNUCAP_CONF) --cxx)
    GNUCAP_CPPFLAGS = $(shell $(GNUCAP_CONF) --cppflags) -DADD_VERSION -DPIC
    GNUCAP_CXXFLAGS = $(shell $(GNUCAP_CONF) --cxxflags)
    GNUCAP_LDFLAGS = $(shell $(GNUCAP_CONF) --ldflags)
	 GNUCAP_LIBDIR   = $(shell $(GNUCAP_CONF) --libdir)
	 GNUCAP_PKGLIBDIR = $(shell $(GNUCAP_CONF) --pkglibdir)
	 GNUCAP_EXEC_PREFIX = $(shell $(GNUCAP_CONF) --exec-prefix)
#	 GNUCAP_PREFIX = $(shell $(GNUCAP_CONF) --prefix)
# TODO complete gnucap-conf
	 GNUCAP_PREFIX = $(shell $(GNUCAP_CONF) --exec-prefix)# BUG, should be prefix!
#	 GNUCAP_DOCDIR = $(shell $(GNUCAP_CONF) --docdir) ... TODO
	 GNUCAP_DOCDIR = $(shell $(GNUCAP_EXEC_PREFIX))/doc/gnucap
else
    $(info no gnucap-conf, this will not work)
endif

WHICH_MAKE = $(shell which make)

GNUCAP_CXXFLAGS+= -fPIC -shared

GNUCAP_MAKE = gnucap.mk${SUFFIX}
EXEC_FILES = ${GNUCAP_MAKE}$(SUFFIX)
PLUGIN_FILES = c_make_attach.so

CLEANFILES = ${EXEC_FILES} *.so

all: $(EXEC_FILES) ${PLUGIN_FILES}

gnucap.mk${SUFFIX}: gnucap.mk.in
	sed -e s/@CXX@/g++/ \
	    -e s/@SUFFIX@/${SUFFIX}/ \
	    -e 's#@PREFIX@#${PREFFIX}#' \
	    -e 's#@GNUCAP_CPPFLAGS@#${GNUCAP_CPPFLAGS}#' \
	    -e 's#@GNUCAP_LDFLAGS@#${GNUCAP_LDFLAGS}#' \
	    -e 's#@GNUCAP_CXXFLAGS@#${GNUCAP_CXXFLAGS}#' \
	    -e 's#@WHICH_MAKE@#${WHICH_MAKE}#' \
	    < $< > $@
	chmod +x $@

c_make_attach.so: MAKE_CPPFLAGS += "-DGNUCAP_MAKE=\"${GNUCAP_MAKE}\""
c_make_attach.so: MAKE_CPPFLAGS += "-DGNUCAP_CPPFLAGS=\"${GNUCAP_CPPFLAGS}\""

%.so: %.cc
	$(CXX) $(CXXFLAGS) $(GNUCAP_CXXFLAGS) $(CPPFLAGS) $(MAKE_CPPFLAGS) $(GNUCAP_CPPFLAGS) $(LDFLAGS) -o $@ $< $(LIBS)

hellocheck: ${PLUGIN_FILES}
	GNUCAP_MAKE=./${GNUCAP_MAKE}\
	   echo end | gnucap${SUFFIX} -a ./c_make_attach.so -a ./hello.cc | grep hello
	
loadcheck: ${EXEC_FILES}
	./gnucap.mk${SUFFIX} bm_wrapper.so
	echo end | gnucap${SUFFIX} -a ./bm_wrapper.so

check: loadcheck hellocheck

.PHONY: check loadcheck hellocheck

install: $(EXEC_FILES) ${PLUGIN_FILES}
	-install -d $(DESTDIR)/$(GNUCAP_EXEC_PREFIX)/bin
	-install -d $(DESTDIR)/$(GNUCAP_PKGLIBDIR)
	install $(EXEC_FILES) $(DESTDIR)/$(GNUCAP_EXEC_PREFIX)/bin
	install $(PLUGIN_FILES) $(DESTDIR)/$(GNUCAP_PKGLIBDIR)

	install -d $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)
	install README $(DESTDIR)$(GNUCAP_DOCDIR)/$(PACKAGE_NAME)

uninstall:
	(cd $(GNUCAP_EXEC_PREFIX)/bin; rm $(EXEC_FILES))

clean:
	rm -f $(CLEANFILES)

distclean: clean
	rm Make.override

Make.override:
	[ -e $@ ] || echo "# here you may override settings" > $@
