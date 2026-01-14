SYSTEMC_HOME    = /usr/local/systemc-2.3.3
TARGET_ARCH     = linux64

SYSTEMC_INC_DIR = $(SYSTEMC_HOME)/include
SYSTEMC_LIB_DIR = $(SYSTEMC_HOME)/lib-$(TARGET_ARCH)

FLAGS           = -g -Wall -pedantic -Wno-long-long \
                 -DSC_INCLUDE_DYNAMIC_PROCESSES -fpermissive \
                 -I$(SYSTEMC_INC_DIR) -I./include
LDFLAGS         = -L$(SYSTEMC_LIB_DIR) -lsystemc -lm

SRCS = src/wb_mem.cpp src/IOctrl.cpp src/main.cpp \
        src/wb_interconnect.cpp src/pe.cpp src/axis_mux.cpp \
        src/axis_broadcast.cpp
OBJS = $(SRCS:.cpp=.o)
	
main:
	g++ -o model $(LDFLAGS) $(FLAGS) $(SRCS)
