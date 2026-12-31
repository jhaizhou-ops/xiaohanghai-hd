// 拍一个进程的窗口：look 进程号 出图.png。窗口隐形着（QA_MONITOR）也拍得到
import CoreGraphics
import Foundation
let pid=Int(CommandLine.arguments[1])!,L=CGWindowListCopyWindowInfo([.optionAll],kCGNullWindowID) as! [[String:Any]]
let W=L.filter{($0[kCGWindowOwnerPID as String] as? Int)==pid}.map{(($0[kCGWindowNumber as String] as! Int),($0[kCGWindowBounds as String] as! [String:Double]))}.max{$0.1["Width"]!*$0.1["Height"]!<$1.1["Width"]!*$1.1["Height"]!}
guard let w=W else{print("没有窗口");exit(1)}
let p=Process();p.executableURL=URL(fileURLWithPath:"/usr/sbin/screencapture");p.arguments=["-x","-o","-l\(w.0)",CommandLine.arguments[2]];try! p.run();p.waitUntilExit();print("窗口",w.0,Int(w.1["Width"]!),Int(w.1["Height"]!))
