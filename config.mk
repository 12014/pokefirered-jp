# Default variables

GAME_VERSION  ?= FIRERED
GAME_REVISION ?= 0
GAME_LANGUAGE ?= JAPANESE
DEBUG         ?= 0
MODERN        ?= 0
COMPARE       ?= 0

# For gbafix
MAKER_CODE  := 01

# Version
ifeq ($(GAME_VERSION),FIRERED)
TITLE       := POKEMON FIRE
GAME_CODE   := BPR
BUILD_NAME  := firered
else
ifeq ($(GAME_VERSION),LEAFGREEN)
TITLE       := POKEMON LEAF
GAME_CODE   := BPG
BUILD_NAME  := leafgreen
else
$(error unknown version $(GAME_VERSION))
endif
endif

# Language
ifeq ($(GAME_LANGUAGE),ENGLISH)
BUILD_NAME  := $(BUILD_NAME)
GAME_CODE   := $(GAME_CODE)E
else ifeq ($(GAME_LANGUAGE),JAPANESE)
BUILD_NAME  := $(BUILD_NAME)_jp
GAME_CODE   := $(GAME_CODE)J
else
$(error unknown language $(GAME_LANGUAGE))
endif

# Revision
ifeq ($(GAME_REVISION),1)
  BUILD_NAME := $(BUILD_NAME)_rev1
else ifeq ($(GAME_REVISION),10)
  BUILD_NAME := $(BUILD_NAME)_switch
else ifneq ($(GAME_REVISION),0)
  $(error unknown revision $(GAME_REVISION))
endif

# Debug
ifeq ($(DEBUG),1)
  ifneq ($(GAME_LANGUAGE),JAPANESE)
    $(error Debug builds require GAME_LANGUAGE=JAPANESE)
  endif
  BUILD_NAME := $(BUILD_NAME)_debug
else ifneq ($(DEBUG),0)
  $(error unknown DEBUG value $(DEBUG))
endif

# Modern GCC
ifeq ($(MODERN), 0)
  BUILD_NAME := $(BUILD_NAME)
else
  BUILD_NAME := $(BUILD_NAME)_modern
endif
