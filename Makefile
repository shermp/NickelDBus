NH_QT_MAJOR ?= 6
include NickelHook/NickelHook.mk

override DBUS_IFACE_NAME := com.github.shermp.nickeldbus
override DBUS_IFACE_XML := src/interface/$(DBUS_IFACE_NAME).xml
override DBUS_IFACE_CFG := $(subst .,-,$(DBUS_IFACE_NAME)).conf
override IFACE_DIR := src/interface
override IFACE_GEN_DIR := $(IFACE_DIR)/qt6

override LIBRARY  := libndb.so
# NDB sources
override SOURCES  += src/ndb/nickeldbus.cc src/ndb/NDBDbus.cc src/ndb/NDBCfmDlg.cc src/ndb/NDBWidgets.cc src/ndb/util.cc $(IFACE_GEN_DIR)/ndb_adapter.cpp
# NM sources
override SOURCES  += NickelMenu/src/util.c NickelMenu/src/action.c NickelMenu/src/action_c.c NickelMenu/src/action_cc.cc NickelMenu/src/kfmon.c
override CFLAGS   += -Wall -Wextra -Werror
override CXXFLAGS += -Wall -Wextra -Werror -Wno-missing-field-initializers

override CPPFLAGS += -I$(IFACE_GEN_DIR) -DNM_CONFIG_DIR='"/mnt/onboard/.adds/nm"'
override CFLAGS   += -DNDB_DBUS_IFACE_NAME='"$(DBUS_IFACE_NAME)"'
override CXXFLAGS += -DNDB_DBUS_IFACE_NAME='"$(DBUS_IFACE_NAME)"'

override PKGCONF  += Qt6DBus Qt6Widgets

override MOCS 	  += src/ndb/NDBDbus.h src/ndb/NDBCfmDlg.h src/ndb/NDBWidgets.h $(IFACE_GEN_DIR)/ndb_adapter.h
override QRCS     += res/ndb.qrc
override GENERATED += res/qndb
res/ndb.rcc.o: override CXXFLAGS += -fvisibility=hidden

override ADAPTER     := $(IFACE_GEN_DIR)/ndb_adapter.h
override ADAPTER_CPP := $(IFACE_GEN_DIR)/ndb_adapter.cpp
override PROXY       := $(IFACE_GEN_DIR)/ndb_proxy.h
override PROXY_CPP   := $(IFACE_GEN_DIR)/ndb_proxy.cpp

override SKIPCONFIGURE += clean-cli clean-interface gitignore-cli dbuscfg doc internal-doc interface

override GITIGNORE += src/interface/qt6/ qdoc/html/

.PHONY: debug cli clean-cli clean-interface gitignore-cli doc internal-doc dbuscfg interface strip

src/cli/qndb: src/cli/qndb.cc src/cli/ndb_cli.cc src/cli/ndb_cli.h $(PROXY) $(PROXY_CPP)
	cd src/cli && $(MAKE)

res/qndb: src/cli/qndb
	cp src/cli/qndb $@
	$(STRIP) --strip-unneeded $@

res/ndb.rcc: res/qndb res/$(DBUS_IFACE_CFG)

interface: $(ADAPTER) $(ADAPTER_CPP) $(PROXY) $(PROXY_CPP)

dbuscfg:
	script/make-dbus-conf.sh res/$(DBUS_IFACE_CFG) $(DBUS_IFACE_NAME)

cli: src/cli/qndb

clean-cli:
	cd src/cli && $(MAKE) clean

clean-interface:
	rm -rf $(IFACE_GEN_DIR)

gitignore-cli:
	cd src/cli && $(MAKE) gitignore

clean: clean-cli clean-interface

gitignore: gitignore-cli

strip: $(LIBRARY)
	$(STRIP) --strip-unneeded $(LIBRARY)

kobo: | strip

internal-doc:
	cd qdoc/config && qdoc NickelDBus.qdocconf
	sed -i 's/This function was introduced in  Qt/This function was introduced in NickelDBus/g' qdoc/html/ndb-ndbdbus.html
doc: internal-doc
	cd qdoc/html && \
	rm ndb.html && \
	rm ndb-ndbcfmdlg* && \
	rm ndb-ndbprogressbar*

debug: CFLAGS += -DDEBUG
debug: CXXFLAGS += -DDEBUG
debug: all

$(filter-out $(ADAPTER_CPP),$(SOURCES)): $(ADAPTER)

$(DBUS_IFACE_XML): src/ndb/NDBDbus.h | $(IFACE_DIR)
	qdbuscpp2xml -S -M -o $@ $<

$(ADAPTER) $(ADAPTER_CPP) &: $(DBUS_IFACE_XML) | $(IFACE_GEN_DIR)
	cd $(IFACE_GEN_DIR) && qdbusxml2cpp -c NDBAdapter -a ndb_adapter ../$(<F)

$(PROXY) $(PROXY_CPP) &: $(DBUS_IFACE_XML) | $(IFACE_GEN_DIR)
	cd $(IFACE_GEN_DIR) && qdbusxml2cpp -c NDBProxy -p ndb_proxy ../$(<F)

$(IFACE_DIR):
	mkdir -p $@

$(IFACE_GEN_DIR):
	mkdir -p $@

include NickelHook/NickelHook.mk
