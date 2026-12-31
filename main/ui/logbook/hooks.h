// 挂钩总表：我们从哪几处接管原程序。打包时 towns/host/bake.c 照它把跳转写进游戏代码的副本，运行时 bridge.c 照它把函数地址填进一页指针。
// 运行时一条指令都不改，手机上代码有签名也能用。改了这张表要重跑 ./main-build town；忘了跑，开游戏时会当场报出来。
// 偏移都是主程序里的。每一处占开头四条指令。
//   HOOK(偏移, 我们的函数)                 换掉，原函数不再用
//   KEEP(偏移, 我们的函数, 存原函数的指针)  换掉，原函数还能照样调（开头四条指令会搬走，里面不许有跳转和取地址，bake.c 会查）
//   SEND(偏移, 去哪)                       一条 bl 改道，去哪在运行时定
//   GATE(偏移, 落点, 值)                   值不是空：带着它（x0）跳到落点；是空：照原样走
//   WORD(偏移, 指令)                       直接换一条指令
//   BODY(名字, 指令…)  CALLS(偏移, 名字)    自己的一小段代码；那一处改成调它
#define MOVZ(r,v) (0x52800000u|(unsigned)(v)<<5|(r))
#define MOVK(r,v) (0x72a00000u|(unsigned)(v)<<5|(r))      // 高 16 位
#define JUMP(from,to) (0x14000000u|(((to)-(from))>>2&0x3ffffffu))
HOOK(0x75890,logbook_info)                                 // 情报菜单。原函数停用，bake.c 把搬走的指令和小段代码放在它的函数体里
WORD(0x6f284,0xd503201f)                                   // 原版开机把 2.2 GB 堆整块清零：刚从系统拿到的内存本来就是零，清一遍只会让它全算成在用
// 存档由另一条线写，几毫秒一份；这边原来每 0.1 秒才看一眼写完没有，存一次三份，画面白白定住 0.3 秒（出海、进港、城里账一变都会自动存）。改成每 2 毫秒看一眼
WORD(0x71e38,MOVZ(19,0x8480)) WORD(0x71e3c,MOVK(19,0x1e))
WORD(0x71888,MOVZ(22,0x8480)) WORD(0x7188c,MOVK(22,0x1e))
// ---------- 图和画布 ----------
KEEP(0xc850,packPic,oldPack)
KEEP(0x72dc0,saveHead,oldBytes)                           // 存档的抬头：海上存的写海域名；里头接大本营的换牌（worldBytes），一处只能挂一个
KEEP(0x8720,veil,oldVeil)                                  // 给画布铺底刷：在城里换成透明的，城镇露在后面
KEEP(0xf6c0,wholePic,oldWhole)
KEEP(0xf840,partPic,oldPart)
KEEP(0x10c40,copyPic,oldCopy)
KEEP(0x3ff30,unfold,oldUnfold)
KEEP(0x40c60,story,oldStory)
KEEP(0x3e740,storyLine,oldLine)                           // 剧情里的每一句话：play/tavern/door.h 换大结局的几句
KEEP(0x3e4c0,taleRun,oldTale)                             // 按住跳过、按住快进：tale.h。一段从头到尾；音乐；停几拍、等一下键、问话、小游戏、黑场、片子、移画那八处
KEEP(0x4a100,taleTune,oldTune)
SEND(0x4984c,talePause)
SEND(0x498cc,taleKey)
SEND(0x4998c,taleAsk)
SEND(0x496ac,taleHands)
SEND(0x49e98,taleVeil)
SEND(0x49b2c,taleUnveil)
SEND(0x49ce0,taleFilm)
SEND(0x49d40,taleGlide)
SEND(0x90d04,taleCaption)
SEND(0x90cd4,taleCaption)                                  // 原程序自己的字幕条等按键
KEEP(0x14e2b0,chamber,oldRoom)
KEEP(0x48240,reel,oldReel)
KEEP(0x46f00,beat,oldBeat)
HOOK(0x41830,slideDown)
HOOK(0x41a30,slideUp)
HOOK(0x41c20,slideRight)
HOOK(0x41e20,slideLeft)
// ---------- 标题 ----------
HOOK(0x7ac50,songHall)
HOOK(0x787e0,salon)
HOOK(0x11ce80,logbook_album)
KEEP(0x171c30,rest,oldRest)
SEND(0xe3378,titleWait)
SEND(0xe3388,titleWait)
SEND(0xe33d0,titleFade)
SEND(0xe33e4,titleFade)
// ---------- 城里 ----------
KEEP(0x150f10,street,oldStreet)
KEEP(0xaeef0,plaza,oldPlaza)
KEEP(0xb0320,passer,oldPasser)                             // 广场的路人和陆上单挑：brawl.h
KEEP(0xad660,meet,oldMeet)
KEEP(0xacbf0,brawl,oldBrawl)
SEND(0xacc74,brawlFoe)
SEND(0xace8c,brawlRun)
SEND(0xacee0,brawlSet)
SEND(0xad1d4,brawlLost)
SEND(0xad308,brawlWon)
SEND(0xad528,brawlEnd)
WORD(0xa9f10,0xd503201f)                                   // 广场的按钮被选中时弹一块白底小签，写着店名、离开广场。三处都不弹：我们的店招和木牌上有字
WORD(0xa9fcc,0xd503201f)
WORD(0xaa08c,0xd503201f)
KEEP(0x14c5e0,townPanel,oldTown)
KEEP(0x14d7a0,datePanel,oldDate)
KEEP(0x151e70,sign,oldSign)
KEEP(0x14ed60,days,oldDays)
KEEP(0x9c4b0,tavernIn,oldTavern)
KEEP(0xa8ae0,courtIn,oldCourt)
KEEP(0x158530,martIn,oldMart)
KEEP(0xa4920,guildIn,oldGuild)
KEEP(0xa6cd0,innIn,oldInn)
KEEP(0xa95e0,shopIn,oldShop)
KEEP(0xb33a0,dockIn,oldDock)
HOOK(0xb6ce0,yardHall)
HOOK(0x1572d0,trade)
HOOK(0x169270,invest)
HOOK(0x1575b0,market)
// ---------- 对话、菜单、选人 ----------
HOOK(0x8db10,menu)
HOOK(0x8f900,speak)
HOOK(0x8f3f0,talk)
KEEP(0x8f6a0,tell,oldTell)
KEEP(0xb3740,stroll,oldStroll)                             // 看过的遗迹、教堂、城门再走进去：右键能翻话
KEEP(0x1302b0,tuned,oldTuned)                              // 放曲子，见 score.h
HOOK(0x119cb0,slots)
HOOK(0xefe30,personPick)
HOOK(0x140ca0,person3)
HOOK(0x13ef40,pad)
HOOK(0x16b990,birthday)
HOOK(0x11dab0,newGame)
HOOK(0xfd3e0,load)
HOOK(0xfd510,sample)
KEEP(0x7df0,upEarly,oldWake)
// ---------- 船、舰队、物品 ----------
KEEP(0x12d750,stout,oldStout)                              // 满耐久、一个人的本事：终极船和七件宝贝在这里添，见 play/lantern/door.h
KEEP(0x12ee40,mend,oldMend)                                // 加减耐久：里头自己抄了一份满耐久的算式，不改就把终极船、新船压回底船的满耐久
KEEP(0xe6630,ability,oldAbility)
KEEP(0x12d6c0,typeOf,oldType)                              // 船型记录、船籍簿上写新船：船厂卖的新船在这里认，见 play/shells/door.h
KEEP(0x124c80,enter,oldEnter)
KEEP(0x4b1e0,grant,oldGrant)                              // 剧情里得一条船：不许写在玩家的船上
HOOK(0x2b040,deck)
HOOK(0x30c80,refit)
HOOK(0x2d6c0,nothing)
HOOK(0x2d8c0,nothing)
HOOK(0x3a240,crew)
HOOK(0x121430,shipView)
HOOK(0x1212a0,shipPick)
HOOK(0x65600,fleetPage)
HOOK(0x1181a0,fleetPick)
HOOK(0x12d1a0,squadSwap)
HOOK(0x12d210,squadTurn)
HOOK(0x12d280,squadLocal)
HOOK(0x87d40,itemPick)
HOOK(0x1538b0,roadNew)
HOOK(0x83950,itemView)
HOOK(0x83b50,itemOne)
// ---------- 海图、寻宝 ----------
HOOK(0x106380,chart)
HOOK(0x1163f0,seaArea)
HOOK(0x106790,order)
HOOK(0xed200,card)
HOOK(0x101b30,quest)
KEEP(0x117850,foePick,oldFoe)
KEEP(0x1174a0,portPick,oldPort)
KEEP(0xb7370,piece,oldPiece)
// 拿走麾下最后一座城的占有率以前先问一声：lastrules.h
KEEP(0x1454c0,shareMove,oldShare)
KEEP(0x145970,portTaken,oldTaken)
KEEP(0x10cf10,plotRun,oldPlot)
KEEP(0xa7b40,letterIn,oldLetter)
SEND(0xa7fec,offerAsk)
SEND(0xa800c,offerAsk)
SEND(0xab5dc,offerAsk)
SEND(0xab6ac,offerAsk)
SEND(0xa2f94,shareThanks)
SEND(0x10cc34,bribeAsk)
KEEP(0x7fc70,belongTo,oldBelong)                           // 东西归谁都从这里过：gains.h
SEND(0x3c36c,curtain)                                      // 3c300 里一段戏演完、叫 3c3b0 撤场的那一条（3c3b0 开头搬不动，挂不上）：enlistrules.h
KEEP(0x4c1f0,enlist,oldEnlist)                            // 伙伴入队、离队都从这里过：enlistrules.h
SEND(0x4c2fc,nothing)                                      // 入队的响声以前先空等半秒：亮相自己有起势，不等，免得城里亮回来闪一下
SEND(0x9ebe8,bought)
HOOK(0x80e20,giftCard)                                     // 剧情里亮宝物的旧小窗，图和字都由 gift.h 画
HOOK(0x7faf0,known)
KEEP(0x8bc10,degrees,oldDegrees)                           // 报宝物的经纬度：hunt.h、retold.h
HOOK(0xb9a60,pieceSet)
HOOK(0xb9f30,pieceShow)
SEND(0xb7678,nothing)                                     // 得残片那一屏，原版先摊开旧图等人点一下，再演新的一块落上去。旧图不画了，这一下等的是全黑一屏，跳过（2026-12-31）
HOOK(0xfe360,ruinView)
SEND(0xb4304,ruinReveal)                                    // 揭画时那段水波，见 hunt.h
HOOK(0xbfa90,cubPicture)
WORD(0xbf9b8,0x52809b0a)                                   // 原函数 bf950：探索的配图横向正中从 750 挪到 1240，左边站着说话的人
WORD(0xbf9c0,0x91136129)
// ---------- 剧情小游戏：games/rules.h ----------
SEND(0x4a3e0,coinGame)                                     // 移硬币
SEND(0x1ba70,denShow)
SEND(0x1ba80,denSkip)
SEND(0x1ba9c,denWait)
SEND(0x196bc,coinMark)
SEND(0x19750,coinMark)
SEND(0x19840,coinMark)
SEND(0x19920,coinMark)
SEND(0x196fc,coinUnmark)
SEND(0x19764,coinUnmark)
SEND(0x198a8,coinUnmark)
SEND(0x199b0,coinUnmark)
SEND(0x19994,denSkip)
SEND(0x4a6f8,nimGame)                                     // 拿硬币
SEND(0xbcfe8,denShow)
SEND(0xbe35c,nimToss)
SEND(0xbe448,denSkip)
SEND(0xbdd74,denSkip)
SEND(0xbdd98,denWait)
SEND(0xbdc88,nimBeat)
SEND(0xbe5c4,nimHide)
SEND(0x4a700,ferryGame)                                   // 过河
SEND(0x2ca0,denShow)
SEND(0x2cb4,denWait)
SEND(0x4a708,jugsGame)                                    // 量水
SEND(0x174c70,denShow)
SEND(0x174c84,denWait)
SEND(0x174b08,jugBeat)
SEND(0x4a718,churchGame)                                  // 教堂
SEND(0x1889c,denShow)
SEND(0x188b0,denWait)
SEND(0x4a720,wallGame)                                    // 石墙
SEND(0x1331e4,denShow)
SEND(0x1331f8,denWait)
SEND(0x132a00,wallEnd)
SEND(0x132a38,wallEnd)
SEND(0x4a710,clockGame)                                   // 追人
SEND(0x14fbc,denShow)
SEND(0x14fd0,denWait)
// 跟着光标的小标签（港名、舰队名、按键说明）：白底黑框黑字改成深棕底、黄铜边、米色字；另外指定过颜色的字不动
BODY(tagFill,MOVZ(1,0x213a),MOVK(1,0xff14),0xd65f03c0)
BODY(tagEdge,MOVZ(1,0x98c8),MOVK(1,0xff50),0xd65f03c0)
BODY(tagInk,0x2a1803e1,MOVZ(9,0),MOVK(9,0xff00),0x6b09003f,0x54000040,0xd65f03c0,MOVZ(1,0xe6f6),MOVK(1,0xffc6),0xd65f03c0)
CALLS(0x31f4,tagFill)
CALLS(0x3220,tagEdge)
CALLS(0x3258,tagInk)
KEEP(0xe4d20,raised,oldRaised)                             // 升级，见 risen.h
SEND(0xe5154,raisedTag)
SEND(0xe5590,raisedSay)
SEND(0xe5478,raisedList)
// ---------- 海上归高清海面 ----------
SEND(0x744f4,nextScene)                                    // 总循环挑场景：原版的航海场景一概不跑，见 watch.h
SEND(0x7450c,nextScene)
SEND(0x151384,streetBeat)                                  // 街上等玩家点选，每帧一次：在这里自动存（ledger.h）
KEEP(0x16c530,waitIn,oldWait)                              // 广场也是：它用的是通用的等待循环
SEND(0x16c570,waitBeat)
SEND(0x1516dc,lbBase+0x1078f0)              // 港口直接出海的那条路也先到选港场景，由 ashore 交接
KEEP(0x8be70,nearby,oldNearby)                            // 两处隔多远：play/casino/gemwork.h
KEEP(0xd8b10,sea?(void*)fight:(void*)oldFight,oldFight)
KEEP(0xdccc0,sea?(void*)portFight:(void*)oldPortFight,oldPortFight)
GATE(0x59fa0,0x59fc8,sea?wScene:NULL)                      // 随机事件 7、8 先问眼前是不是海上场景、四周是不是开阔海面：场景换成值班用的这一个
GATE(0x59fe8,0x5a010,sea?wScene:NULL)
KEEP(0x48440,roll,oldRoll)                                // 片尾名单垫暗影
// ---------- 大本营换牌（play/homeport/swap.h） ----------
KEEP(0x1779a0,worldHour,oldHour)
KEEP(0x176600,worldNew,oldNew)
HOOK(0x167390,goldPut)                                     // 记下一条黄金航线：play/homeport/roads.h 分清大本营和真江户
KEEP(0xe56f0,expBoth,oldExpBoth)                           // 长经验的三个口子：play/cheat/rules.h
KEEP(0xe58c0,expSea,oldExpSea)
KEEP(0xe59b0,expWar,oldExpWar)
KEEP(0x71b30,slotStore,oldStore)                            // 写、读一格存档：纹章跟着一起
KEEP(0x73890,slotFetch,oldFetch)                          // 读完接着认大本营的账（hpLoaded），一处只能挂一个
#undef HOOK
#undef KEEP
#undef SEND
#undef GATE
#undef WORD
#undef BODY
#undef CALLS
