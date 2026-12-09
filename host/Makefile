# PC test build of the emulation (no window): host/zx_host
#   make -C host        ->  host/zx_host
CXX ?= g++
TOP := ..
SRCS := $(addprefix $(TOP)/src/espectrum/,CPU.cpp Z80_JLS.cpp MemESP.cpp Ports.cpp AySound.cpp Video.cpp Snapshot.cpp Tape.cpp Tape_TZX.cpp disk/wd1793.cpp) \
        $(addprefix $(TOP)/src/gw/,gw_esp.cpp gw_video.cpp gw_roms.cpp gw_osd.cpp gw_fdc.cpp) zx_host.cpp
CXXFLAGS := -std=gnu++17 -O2 -g -DGW_PORT -DGW_HOST -include gw_espcompat.h \
            -I$(TOP)/src/compat -I$(TOP)/src/espectrum -I$(TOP)/src/gw -w
OBJS := $(patsubst $(TOP)/%,build/%,$(SRCS:.cpp=.o))
OBJS := $(patsubst %.cpp,build/%.o,$(OBJS))
zx_host: $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@
clean:
	rm -f zx_host
