MINGW ?= C:/msys64/mingw64

MODULES = cli tagger structures

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -I. -I$(MINGW)/include/taglib
LDFLAGS  = -L$(MINGW)/lib -ltag

SRCS = $(foreach m,$(MODULES),$(wildcard $(m)/*.cpp))
HDRS = $(foreach m,$(MODULES),$(wildcard $(m)/*.h))

ifeq ($(OS),Windows_NT)
    TARGET   = peach_tag.exe
    LDFLAGS += -municode
    RM       = del /Q
else
    TARGET   = peach_tag
    RM       = rm -f
endif

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) "$(FILE)"

clean:
	-$(RM) $(TARGET)

.PHONY: run clean
