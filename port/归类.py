"""最后两个资源包的归类表：每个文件归哪一份、哪来的。只此一处，拆包、合包、来源说明都读它。前三份（自己做的、照原版重画的、模型许可有地域限制的）合成美术资源包，第四份是游戏资源包。
白名单：说得清来路的才进美术包，没写到的一律归游戏包。
归类.py 单子…   单子每行：大小<TAB>路径（带 编译/ 素材/ 资源包/ 苹果/ 开头），打印各归哪份、多大"""
import re
# 从原版取出来的台词和表，25 份：公开的代码里不收（快照.py），全归游戏资源包。来历见 交接/公开版的数字和台词.md
HELD=('main/talk119.inc','main/roster105.h','main/coasts/sailing/source/seaflow.inc','main/coasts/sailing/source/tradewind.inc','main/model/sails34.h','main/model/stockrig.h','main/model/hd41.json',
    'main/model/stocktab.h','main/model/complements.h','main/model/complements.json','main/model/compartments.json','main/model/sockets34.json','main/coasts/reference/atlas/sites.csv','main/coasts/sailing/assets/ports.tsv','main/coasts/sailing/assets/edges.tsv',
    'main/coasts/sailing/source/shore_sites.json','main/ui/logbook/dues.inc','main/ui/logbook/retold.h','main/play/tavern/ending.inc','main/towns/ports/atlas/ports.csv',
    'main/coasts/reference/atlas/game.csv','main/coasts/reference/atlas/ports.js','main/coasts/atlas/ports.js','main/towns/ports/atlas/products.json','main/towns/ports/atlas/survey.json')
美,重,域,游='美术','美术·照原版重画','美术·模型授权有地域限制','游戏'
S='(?:编译|素材|资源包|苹果)/';A=S+'main/ui/logbook/art/';C=S+'main/coasts/sailing/assets/'
# 从上往下，先中先算。每行：路径、归哪份、来路
R=[(re.compile(r),b,w) for r,b,w in (
 # ---- 原版，或者掺着原版 ----
 (r'编译/port/gen/run/',游,'对账答案：原版规则跑出来的世界状态'),
 (r'苹果/build/',游,'原版数据包和改写过的原版程序'),
 (S+r'main/towns/host/(baked|run)/',游,'改写、挂好钩子的原版程序，开局存档'),
 (S+r'main/(talk119\.inc|roster105\.h)$',游,'原版台词、人物资质'),
 (S+r'main/coasts/sailing/source/(seaflow|tradewind)\.inc$|'+S+r'main/model/(sails34|stockrig)\.h$|'+S+r'main/model/hd41\.json$|'+S+r'main/coasts/(?:reference/)?atlas/(game\.csv|ports\.js)$|'+S+r'main/towns/ports/atlas/(products|survey)\.json$|'+S+r'main/coasts/sailing/assets/ports\.tsv$|'+S+r'main/model/rig\.json$',游,'从原版取出来的表'),
 (S+r'.*(^|/)(sc|tc)_slot\d+$|'+S+r'.*/(save|cases)/',游,'原版格式的开局存档'),
 (S+r'main/romfs(\.app)?\.(pack|sum)$',游,'原版数据包，图换过；重画的那些段另拆，见 两包.py'),
 (S+r'main/(story|portraits|ui|towns)/romfs/',游,'原版格式的图包；重画的那些段另拆'),
 (C+r'(world|itineraries|patches|direct|leeway|inlets|landforms|straits|canal\d|district-relief|edges|courses)\b',游,'海图、航线：由原版世界地图和航线转成，或者拿它算的'),
 (C+r'chart\.png$|'+S+r'main/coasts/sailing/build/(fairways|tracks|tables)',游,'拿原版世界地图算出来的'),
 (A+r'scene/logo',重,'标题 logo：照原版 logo 的样子重做'),
 # ---- 声音 ----
 (S+r'main/melee/sfx/(plank\d|stab|squelch)\.wav$',美,'Freesound，CC0'),
 (S+r'.*\.(wav|m4a|pcm|mp3|caf)$|'+S+r'.*(sounds|afloat)\.pack$',游,'原作录音、Sonniss 录音，或者来路没追完'),
 # ---- 视频模型、立体模型出的 ----
 (S+r'main/melee/(fig|moves)/|'+S+r'main/melee/spell/(?!world/)',域,'白刃战人物动作、奥义：MiniMax H3；人物照原版立绘'),
 (S+r'main/towns/ports/(crowd/(?!cover/)|rows/)|'+S+r'main/towns/host/(fort|street|quay)\.pack$',域,'城里的行人、广场主角：MiniMax H3'),
 (S+r'main/play/casino/art/.*(\.mov|\.hide\.pack)$',域,'赌场对手的动作：MiniMax H3'),
 (S+r'main/figure/art/[^/]*\.mov$',域,'换船首像的工匠：MiniMax H3'),
 (S+r'main/ui/logbook/games/art/(ferry|\w+_(life|lift|dolls|open|pour|toast|smug|drink))',域,'小游戏里会动的几张：MiniMax H3；场景照原版重画'),
 (S+r'main/model/(figure|proof)/|'+S+r'main/figure/art/relic/',域,'船首像、霸者之证：混元 3D 2.1；同时是照原版重画的'),
 (S+r'main/model/legend/',域,'终极船和新船型：船身自己用代码造，大件雕刻是混元 3D 2.1'),
 # ---- 照原版重画 ----
 (A+r'(bust|say|sit|stand|hero|salon)/|'+A+r'say\.webp$|'+S+r'main/melee/board/(face|stand)/',重,'人物立绘：OpenAI 图片模型，照原版立绘重画'),
 (A+r'(love|tavern|hall)/',重,'人物场景：OpenAI 图片模型；里头有原版的人物'),
 (A+r'(item|real|goods|zodiac|kit)/',重,'宝物、货物、小件：OpenAI 图片模型，照原版的重画'),
 (A+r'(deck/(hull|room)|refit/|wonder/(ruin|proof)|legend/(seen|shade))',重,'船舱、甲板图、改装、遗迹、霸者之证：OpenAI 图片模型，和原版同一构图，或者画的是原版的东西'),
 (A+r'court/',重,'各处的君主、总督：OpenAI 图片模型，脸照原版立绘'),
 (A+r'chart/\d',重,'整屏海图：自己用代码画，七片海的岸线照原版海图描过'),
 (A+r'(oldmap|hunt)/',重,'古地图、遗迹：OpenAI 图片模型，照原版的重画'),
 (S+r'main/qa/boarding/|'+S+r'main/melee/vista/shade',域,'奥义的名字卡、道具，帆上的人影：跟着白刃战人物走，人影出自 MiniMax H3'),
 (S+r'main/ui/logbook/games/',重,'小游戏场景：OpenAI 图片模型，照原版重画'),
 # ---- 字体 ----
 (S+r'main/towns/navigation/fonts/(LXGWWenKaiScreen\.ttf|MaShanZheng-Regular\.ttf|[^/]*OFL\.txt)$',美,'霞鹜文楷屏幕阅读版、马善政，SIL OFL 1.1，原件没改'),
 (S+r'.*\.(ttf|otf)$',游,'裁过的字体，还没改名'),
 # ---- 开源库 ----
 (r'编译/port/(gen/android/lib|dl)/|素材/许可/|'+S+r'main/licenses/',美,'开源库和许可证原文'),
 # ---- 自己的 ----
 (S+r'main/coasts/(reference/(lisboa|shore)|build/P55)/|'+S+r'main/coasts/sailing/source/material/',美,'里斯本、大阪两座港的模型、植物、房屋材质：自己用代码造，材质底子是 OpenAI 图片模型'),
 (r'苹果/main/pack/[a-z]+\.sum$|苹果/(快捷方式|借素材)\.txt$',美,'清单'),
 (S+r'.*\.vk/|'+S+r'.*\.(metallib|metal)$|'+S+r'main/coasts/sailing/(build/bin|shapes)|'+S+r'main/towns/assets/shaders/|素材/main/shaders\.tag$|编译/port/gen/gpu/',美,'着色器，自己写的'),
 (A+r'(ship|float|top|refit|deck|good|legend|lamp|wonder|home|chart|scene|sea)/|'+A+r'[^/]+\.(jpg|png|webp)$',美,'页面、场景、名胜、船图：OpenAI 图片模型出的底，自己合成；船图拍自己的船模'),
 (S+r'main/melee/(deck|board|vista)/|'+S+r'main/melee/spell/world/',美,'甲板、远景、按钮：OpenAI 图片模型，自己分层'),
 (S+r'main/model/',美,'船模：自己用代码造的'),
 (S+r'main/figure/art/(bay|cabin|shed)\.pack$',美,'船坞、船舱场景：OpenAI 图片模型'),
 (C+r'(relief|foothills|terrain|wetland)\b',美,'海岸高程：Mapzen Terrain Tiles（SRTM、GMTED2010、ETOPO1 等）加工'),
 (C+r'(crowns|skins|kit|forts?|fort-\d+|fronts|frontdeep|district|districts|lots|wards|streets|lanes|handwork|joinery|reveals|facades|townstyles|craft|craftskin|traffic|omen|plumes|wake|waterfront|ports)\b',美,'城、码头、港里的船、异象：自己用代码造，贴图底子是 OpenAI 图片模型'),
 (S+r'main/play/(casino|homeport|landmark|crest|lantern)/',美,'赌场、大本营、名胜、纹章、黑市：自己造的模型，OpenAI 图片模型的底'),
 (S+r'main/towns/(assets|passage|square|navigation|water|art|ports)/',重,'城镇街景、码头、招牌：OpenAI 图片模型，照原版的城镇图重画，自己分层'),
 (r'编译/main/app/icon/|编译/port/gen/android/base\.apk$|素材/res\.txt$|资源包/res\.tsv$',美,'图标、清单'),
 (S+r'main/melee/moves/win\.json$',美,'自己排的'),
)]
NO=re.compile(r'__pycache__|\.DS_Store$|\.pyc$')      # 不是素材，哪份都不收
def 归(p):
    if p.split('/',1)[-1] in HELD:return 游,'从原版取出来的台词和表'
    for r,b,w in R:
        if r.match(p):return b,w
    return 游,'来路没追清，先不收'
if __name__=='__main__':
    import sys,collections
    s=collections.defaultdict(lambda:[0,0,'']);t=collections.Counter()
    for f in sys.argv[1:]:
        for l in open(f):z,p=l.rstrip('\n').split('\t',1);b,w=归(p);x=s[b,p.split('/')[0],w];x[0]+=int(z);x[1]+=1;x[2]=x[2] or p;t[b,p.split('/')[0]]+=int(z)
    for (b,k),z in sorted(t.items()):print(f'{z/1e6:9.1f} MB {b} ← {k}')
    print()
    for (b,k,w),(z,n,e) in sorted(s.items(),key=lambda q:(q[0][0],-q[1][0])):print(f'{z/1e6:8.1f}\t{n}\t{b}\t{k}\t{w}\t{e}')
