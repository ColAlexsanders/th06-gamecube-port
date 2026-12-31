#---------------------------------------------------------------------------------
# Clear the implicit built in rules
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
# For this project, DEVKITPPC must point to /opt/devkitpro/devkitPPC
# The libogc2 include/lib paths are at /opt/devkitpro/libogc2/gamecube
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITPPC)),)
$(error "Please set DEVKITPPC in your environment. export DEVKITPPC=/opt/devkitpro/devkitPPC")
endif

include $(DEVKITPPC)/gamecube_rules

#---------------------------------------------------------------------------------
# Override to use libogc2 instead of libogc
#---------------------------------------------------------------------------------
export LIBOGC_INC := /opt/devkitpro/libogc2/gamecube/include
export LIBOGC_LIB := /opt/devkitpro/libogc2/gamecube/lib

#---------------------------------------------------------------------------------
# Match the flags libogc2 and libfat were built with, so their small-data accesses
# (r2/r13 relative) have valid base registers set up by the CRT.
#---------------------------------------------------------------------------------
MACHDEP += -mcall-sysv -msdata=sysv

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# INCLUDES is a list of directories containing extra header files
#---------------------------------------------------------------------------------
TARGET		:=	$(notdir $(CURDIR))
BUILD		:=	build
SOURCES		:=	source/game/modified source/platform source/game/modified/graphics source/game/modified/midi source/game/modified/pbg3 source/game/modified/thirdparty source/platform/gx
DATA		:=	data  
INCLUDES	:=	source/platform source/game/modified source/platform/gx

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------

CFLAGS	= -g -O2 -Wall $(MACHDEP) $(INCLUDE)
CXXFLAGS	=	$(CFLAGS)

LDFLAGS	=	-g $(MACHDEP) -Wl,-Map,$(notdir $@).map

#---------------------------------------------------------------------------------
# any extra libraries we wish to link with the project
#---------------------------------------------------------------------------------
LIBS	:=	-lfat -logc -lm

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS	:=

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
					$(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

#---------------------------------------------------------------------------------
# automatically build a list of object files for our project
#---------------------------------------------------------------------------------
CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
sFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.S)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

# Exclude desktop OpenGL implementations for GameCube port
CPPFILES := $(filter-out FixedFunctionGL.cpp Software.cpp WebGL.cpp GLFunc.cpp,$(CPPFILES))

#---------------------------------------------------------------------------------
# use CXX for linking C++ projects, CC for standard C
#---------------------------------------------------------------------------------
ifeq ($(strip $(CPPFILES)),)
	export LD	:=	$(CC)
else
	export LD	:=	$(CXX)
endif

export OFILES_BIN	:=	$(addsuffix .o,$(BINFILES))
export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(sFILES:.s=.o) $(SFILES:.S=.o)
export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES := $(addsuffix .h,$(subst .,_,$(BINFILES)))

#---------------------------------------------------------------------------------
# build a list of include paths
#---------------------------------------------------------------------------------
export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
					$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
					-I$(CURDIR)/$(BUILD) \
					-I$(LIBOGC_INC)

#---------------------------------------------------------------------------------
# build a list of library paths
#---------------------------------------------------------------------------------
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib) \
					-L$(LIBOGC_LIB)

export OUTPUT	:=	$(CURDIR)/$(TARGET)
.PHONY: $(BUILD) clean

# check-compdb and others are declared above $(BUILD), so pin the default goal.
.DEFAULT_GOAL := $(BUILD)

#---------------------------------------------------------------------------------
# Warn when the source list changed since the last 'make compdb'. The clangd
# compilation database IS .compdb/compile_commands.json; the stamp is just the
# sorted source list that database was generated from.
#---------------------------------------------------------------------------------
COMPDB_STAMP := .compdb/sources.txt

# compdb gets called either if `make compdb` is ran manually, or if there is a stamp mismatch
# between the source files and the COMPDB_STAMP.
.PHONY: check-compdb
check-compdb:
ifneq ($(IN_COMPDB_BUILD),1)
	@echo "$(sort $(CPPFILES) $(CFILES))" | tr ' ' '\n' | cmp -s $(COMPDB_STAMP) - || { echo "source list changed - regenerating clangd compilation database"; $(MAKE) --no-print-directory compdb; }
endif

#---------------------------------------------------------------------------------
$(BUILD): check-compdb
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

# Database regeneration is automatic. When the source list changes, check-compdb calls
# compdb, which does a clean rebuild because the generator only records files compiled
# in the same run. Flags and toolchain version changes made in .clangd require manual 
# regeneration through `make compdb` since the stamp doesn't store flags, nor should 
# there really be a file which does because I don't add them often enough

#---------------------------------------------------------------------------------
# Regenerate compile_commands.json for clangd
#---------------------------------------------------------------------------------
.PHONY: compdb
compdb:
	@$(MAKE) clean
	# 1. GENERATE_COMPILE_COMMANDS is used to record devkitPPC's GCC invocation into the
	#    compile_commands.json file, allowing for clangd to properly parse the files and 
	#    not return a bunch of nonsensical errors
	# 2. IN_COMPDB_BUILD is set to 1 here as a guard for cases where `make compdb` is 
	#    manually ran due to the source list changing. Since this is calling make with
	#    no target, it runs the default one which has check-compdb as a prerequisite. 
	#    This makes it to where the check gets skipped because it would call compdb anyway
	#    due to the stamp not being up-to-date.
	@IN_COMPDB_BUILD=1 GENERATE_COMPILE_COMMANDS=1 $(MAKE)
	@mkdir -p .compdb
	@cp $(BUILD)/compile_commands.json .compdb/compile_commands.json
	@echo "$(sort $(CPPFILES) $(CFILES))" | tr ' ' '\n' > $(COMPDB_STAMP)

#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# This rule links in binary data with the .dat extension
#---------------------------------------------------------------------------------
%.dat.o	%_dat.h :	%.dat
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	$(bin2o)

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(OUTPUT).dol: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

$(OFILES_SOURCES) : $(HFILES)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).dol

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
