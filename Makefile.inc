mkfile_path := $(dir $(lastword $(MAKEFILE_LIST)))

APPL_CXXOBJS += \
	Controller.o \
	Tracer.o \
	Hardware.o \

SRCLANG := c++

APPL_DIRS += $(mkfile_path)Controller $(mkfile_path)Tracer $(mkfile_path)Hardware

INCLUDES += \
	-I$(mkfile_path)../../../drivers/include \
	-I$(mkfile_path)../../../drivers/include/spike \
	-I$(mkfile_path)../../../drivers/include/libcpp/spike \
	-I$(mkfile_path)Controller \
	-I$(mkfile_path)Tracer \
	-I$(mkfile_path)Hardware \
