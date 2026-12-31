#!/bin/zsh
# Mac 单独版签名、公证，照作者另一个游戏的办法（kys-hd/pipeline/export/mac_notarize.sh），证书和账号也用那一套。凭据都在 ~/.appstoreconnect 和专用钥匙串里，这里不写、不打印。
#   notarize.sh 签 [放哪] [哪个应用]    默认签 app/bin/mac 里那份；别的（比如 Intel 试验版）写上路径，放哪也要另写一处，别和默认的混。用开发者证书签名，开强化运行时，核一遍。不把应用传给任何人（只向苹果的时间戳服务器要一个时刻，传的是签名的摘要）
#   notarize.sh 传 [放哪]    把签好的整个应用传给苹果公证，过了钉上票据、出 zip。**只在出最终包、作者点了头以后跑**
# 先 ./main-build town、all、check，再 app/mac/build.py。默认放 app/bin/mac公证
set -eu; M=${0:A:h:h:h}; OUT=${2:-$M/app/bin/mac公证}; SRC=${3:-$M/app/bin/mac/小航海时代.app}; if [[ ${1:-} == 传 ]]; then A=($OUT/*.app(N)); (( $#A == 1 )) || { echo "$OUT 里要正好一个签好的应用，现在 $#A 个"; exit 1; }; APP=$A[1]; else APP=$OUT/${SRC:t}; fi; D=$HOME/.appstoreconnect/devid; KC=$HOME/Library/Keychains/kyshd-devid.keychain-db
case ${1:-} in
签)
  [[ -d $SRC ]] || { echo "先跑 app/mac/build.py"; exit 1; }
  [[ -z "$(git -C $M status --porcelain -uno -- $M)" ]] || { echo "main/ 里有没提交的改动，正式包只从提交过的打"; exit 1; }
  $M/../.venv/bin/python -B $M/app/leak.py $SRC || { echo "带着本机路径，不签"; exit 1; }
  rm -rf $OUT; mkdir -p $OUT; cp -Rc $SRC $APP; xattr -cr $APP; security unlock-keychain -p "$(cat $D/kc2.pass)" $KC
  ID=$(security find-identity -v -p codesigning $KC | sed -n 's/.*"\(Developer ID Application:.*\)"/\1/p' | head -1); [[ -n $ID ]] || { echo "专用钥匙串里没有开发者证书"; exit 1; }
  # 原版机器码是开起来以后从文件里读进来、改成能执行的：少了 allow-unsigned-executable-memory，一开就被系统杀掉（2026-12-26 试过）
  cat > $OUT/ent.plist <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>com.apple.security.cs.allow-jit</key><true/>
<key>com.apple.security.cs.allow-unsigned-executable-memory</key><true/>
<key>com.apple.security.cs.disable-library-validation</key><true/>
</dict></plist>
P
  codesign --force --timestamp --options runtime --entitlements $OUT/ent.plist --keychain $KC -s "$ID" $APP; rm $OUT/ent.plist; security lock-keychain $KC
  codesign --verify --strict --deep $APP; codesign -dv $APP 2>&1 | grep "^Identifier\|flags=\|^Timestamp"; echo "签好了：$APP";;
传)
  codesign --verify --strict --deep $APP; print -n "要把整个应用传给苹果公证，用的是作者的账号。确定就输入“传”：（${APP:t}）"; read -r a; [[ $a == 传 ]] || { echo "没传"; exit 1; }
  ditto -c -k --keepParent $APP $OUT/up.zip; set -a; . $HOME/.appstoreconnect/xbl.env; set +a
  xcrun notarytool submit $OUT/up.zip --key "$HOME/.appstoreconnect/private_keys/AuthKey_${ASC_KEY_ID}.p8" --key-id "$ASC_KEY_ID" --issuer "$ASC_ISSUER" --wait > $OUT/notary.log 2>&1 || true; rm $OUT/up.zip
  grep 'status:' $OUT/notary.log | tail -1; grep -q 'status: Accepted' $OUT/notary.log || { echo "公证没过，见 $OUT/notary.log"; exit 3; }
  xcrun stapler staple $APP | tail -1; V=$(plutil -extract CFBundleShortVersionString raw $APP/Contents/Info.plist).$(plutil -extract CFBundleVersion raw $APP/Contents/Info.plist); ditto -c -k --sequesterRsrc --keepParent $APP $OUT/${APP:t:r}-Mac-$V.zip; spctl -a -vv -t exec $APP 2>&1 | head -3; shasum -a 256 $OUT/*.zip;;
*) sed -n '2,6s/^# //p' $0; exit 1;;
esac
