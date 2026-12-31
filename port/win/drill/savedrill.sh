# 编存盘演练件：zsh port/win/drill/savedrill.sh 出名.exe [旧提交]。给了旧提交，就拿那一版的 hle_save.c 和 save.c 编，好比改前改后
# 三样少一样都不对：-D_FILE_OFFSET_BITS=64（少了 struct stat 小一圈，栈被写坏）；apple.c 单独带 -DPORT_WIN_POSIX（少了 free 自己叫自己，空转）；一起动定成二进制（save_rt.c）
set -e;cd "${0:A:h}/../../..";B=$(ls -d $PWD/port/dl/mingw/llvm-mingw-*/bin | head -1);T=$(mktemp -d);C=$B/x86_64-w64-mingw32-clang;I=main/kernel/host;M=port/win/drill/save.c
if [ -n "$2" ];then mkdir $T/host;for f in $(git ls-tree --name-only $2 main/kernel/host/ | grep '\.[ch]$');do git show $2:$f > $T/host/${f:t};done;git show $2:$M > $T/save.c;I=$T/host;M=$T/save.c;fi
F=(-march=x86-64-v2 -D_WIN32_WINNT=0x0A00 -D_FILE_OFFSET_BITS=64 -Iport/win -isystem port/win/inc -Iport/rt -include port/win/unix.h -I$I -Imain/kernel -Imain/app -O2 -w -fno-strict-aliasing -fwrapv)
$C $F -DPORT_WIN_POSIX -c port/win/apple.c -o $T/apple.o;$C -w -c port/win/drill/save_rt.c -o $T/rt.o;$C $F -static $M $T/apple.o $T/rt.o -lpthread -lsynchronization -lwinmm -ladvapi32 -lshell32 -lole32 -o "$1";rm -r $T;ls -l "$1"
