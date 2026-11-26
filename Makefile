APP_NAME      := analysis

SOURCE_FILES  := analysis.cc
USES_RFIO     := no
USES_ORACLE   := no
USES_GFORTRAN := yes

include $(HADDIR)/hades.def.mk

HYDRA_LIBS    += -lDst
#HYDRA_LIBS    += -lDst -lEvtChara

#CPP_FLAGS     += -std=c++14

.PHONY:  default
default: clean build install

include $(HADDIR)/hades.app.mk

