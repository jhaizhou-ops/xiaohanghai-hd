# 规则内核：原版程序在这一层上跑（系统调用、线程、存取文件、声音、手柄、画图命令），连同城镇和界面的画面代码，收成一块 town.o，由 coasts/sailing/build.py 链进游戏。
# 平常不直接跑，由 towns/host/build.sh 叫。iPhone 照 make -n 的同一份清单换目标系统编（app/ios/kernel.py），安卓和 Windows 也是（port/host.py）
PYTHON ?= python3
MIN ?= 14.0
M = ../..
GEN = gen
vpath %.c $(M)/ui/logbook $(M)/towns/host $(M)/play/casino
vpath %.m $(M)/ui/logbook $(M)/towns/host $(M)/play/crest $(M)/play/casino $(M)/app
CORE = $(sort $(wildcard *.c *.m *.S))
GFX = $(sort $(wildcard ../gfx/*.c ../gfx/nvn/*.c ../gfx/nvn/*.S))
OURS = bridge.c book.c input.m pages.m sealink.m pen.m town.m easel.m crest.m paint.m table.m sound.m shelf.m room.m front.m
FLAGS = -O2 -g -Wall -Werror=unguarded-availability -mmacosx-version-min=$(MIN) -fno-common -fobjc-arc \
  -I. -I../gfx/nvn -I../gfx/nvn/include -I$(M)/towns/host -I$(M)/ui/logbook -I$(M)/play/crest -I$(M)/towns/ports -I$(M)/pack
OBJ = $(foreach s,$(CORE) $(OURS),$(GEN)/obj/host/$(s).o) $(foreach s,$(GFX),$(GEN)/obj/gfx/$(s:../gfx/%=%).o)
town.o: $(OBJ) $(M)/app/link.h $(M)/app/input.h $(M)/app/names.py Makefile
	"$(PYTHON)" -B $(M)/app/names.py >$(GEN)/names
	ld -r -arch arm64 -exported_symbols_list $(GEN)/names $(OBJ) -o $@.new && mv $@.new $@
$(GEN)/obj/host/%.o: % Makefile
	@mkdir -p $(@D)
	clang $(FLAGS) $(EXTRA) -MMD -MP -c $< -o $@
$(GEN)/obj/gfx/%.o: ../gfx/% Makefile
	@mkdir -p $(@D)
	clang $(FLAGS) $(EXTRA) -MMD -MP -c $< -o $@
-include $(OBJ:.o=.d)
# 不再编的源文件留下的中间件和依赖记录，扔掉：qa/main/towns.py 照依赖记录查新旧
prune:
	@rm -f $(foreach o,$(filter-out $(OBJ),$(shell find $(GEN)/obj -name '*.o' 2>/dev/null)),$(o) $(o:.o=.d))
.PHONY: prune
# 城里的台子（towns/host/bench.m），走查用，平常不编
bench: $(OBJ) $(M)/towns/host/bench.m $(M)/bin/melee.o
	clang -mmacosx-version-min=$(MIN) -w -fobjc-arc -lc++ $(M)/towns/host/bench.m $(OBJ) $(M)/bin/melee.o -lcompression -lz -undefined dynamic_lookup \
	  $(foreach f,Foundation Metal MetalKit MetalPerformanceShaders AVFAudio AVFoundation AppKit QuartzCore IOSurface CoreText ImageIO CoreGraphics GameController AudioToolbox CoreAudio CoreMedia CoreVideo UniformTypeIdentifiers VideoToolbox,-framework $(f)) -o $@
