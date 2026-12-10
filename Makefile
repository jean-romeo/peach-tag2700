MINGW ?= C:/msys64/mingw64

MODULES = cli library tagger structures

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -I. -I$(MINGW)/include/taglib
LDLIBS   = -L$(MINGW)/lib -ltag

SRCS      = $(foreach m,$(MODULES),$(wildcard $(m)/*.cpp))
HDRS      = $(foreach m,$(MODULES),$(wildcard $(m)/*.h))
CORE_SRCS = $(filter-out cli/%,$(SRCS))

ifeq ($(OS),Windows_NT)
    SHELL    = cmd.exe
    EXE      = .exe
    APPFLAGS = -municode -lole32 -luuid
    RM       = del /Q
    NO_ERR   = 2>nul
    os_path  = .\$(subst /,\,$(1))
    os_files = $(subst /,\,$(1))
else
    EXE      =
    APPFLAGS =
    RM       = rm -f
    NO_ERR   = 2>/dev/null
    os_path  = ./$(1)
    os_files = $(1)
endif

TARGET     = peach_tag$(EXE)
TEST_SRCS  = $(wildcard tests/test_*.cpp)
TEST_BINS  = $(TEST_SRCS:.cpp=$(EXE))

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDLIBS) $(APPFLAGS)

tests/%$(EXE): tests/%.cpp $(CORE_SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $< $(CORE_SRCS) -o $@ $(LDLIBS)

test: $(TEST_BINS)
	$(foreach t,$(TEST_BINS),$(call os_path,$(t)) &&) echo all tests passed

demo: tests/make_demo$(EXE)
	$(call os_path,tests/make_demo$(EXE)) demo_music

run: $(TARGET)
	$(call os_path,$(TARGET)) "$(FILE)"

clean:
	-$(RM) $(call os_files,$(TARGET) $(TEST_BINS) tests/make_demo$(EXE)) $(NO_ERR)

.PHONY: test demo run clean
