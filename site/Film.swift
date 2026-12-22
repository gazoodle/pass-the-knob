// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import CoreGraphics
import ImageIO
import Foundation

func load(_ path: String) -> CGImage {
    let source = CGImageSourceCreateWithURL(URL(fileURLWithPath:path) as CFURL, nil)!
    return CGImageSourceCreateImageAtIndex(source, 0, nil)!
}
func surface(_ w:Int, _ h:Int) -> CGContext {
    CGContext(data:nil,width:w,height:h,bitsPerComponent:8,bytesPerRow:w*4,
              space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.noneSkipLast.rawValue)!
}
let logo = load("../docs/first-twist.png")
// Replace the original prop with a clean palm before placing the smaller dial.
func palm(_ c: CGContext, _ x: CGFloat, _ base: CGFloat, _ w: CGFloat, _ h: CGFloat) {
    let patch = surface(640,480)
    patch.interpolationQuality = .high
    patch.draw(load("build/sources/palm.png"),in:CGRect(x:0,y:0,width:640,height:480))
    let dst = c.data!.assumingMemoryBound(to: UInt8.self)
    let src = patch.data!.assumingMemoryBound(to: UInt8.self)
    for j in 0..<480 {
        for i in 0..<640 {
            let d = hypot((Double(i)-340)/245,(Double(j)-219)/177)
            let mix = min(1,max(0,(1-d)*8))
            let r = hypot((Double(i+700)-x)/w,(Double(j+330)-base)/h)
            let shadow = 1-0.82*exp(-max(0,r-1)*7)
            for k in 0..<3 {
                let p = ((j+330)*c.width+i+700)*4+k
                dst[p] = UInt8(Double(dst[p])*(1-mix)+Double(src[(j*640+i)*4+k])*mix*shadow)
            }
        }
    }
}
// Coordinates start at the top left. Home uses equal top and base ellipses.
func housing(_ c: CGContext, _ name:String, _ x:CGFloat, _ y:CGFloat, _ w:CGFloat, _ h:CGFloat) {
    let bytes = c.data!.assumingMemoryBound(to: UInt8.self)
    let macro = name == "pass"
    let footX = x - (macro ? 10 : 0)
    let homeShot = name == "home"
    let footY = y + (macro ? 114 : homeShot ? 54 : 60)
    if homeShot { palm(c,x,footY,w,h) }
    let radius = macro ? 298.0 : w
    let bottomH = macro ? 226.0 : h
    for j in Int(y-0.45*h)...Int(footY+bottomH) {
        for i in Int(footX-radius)...Int(footX+radius) {
            let p = bytes + (j * c.width + i) * 4
            let r = Double(p[0]), g = Double(p[1]), b = Double(p[2])
            // Feather the colour key at the edge of the metal.
            let u = max(-1.0,min(1.0,(Double(i)-footX)/radius))
            let arc = sqrt(1-u*u)
            let bottom = footY + bottomH*arc
            let coverage = min(w-abs(Double(i)-x)+0.5, bottom-Double(j)+0.5,Double(j)-y+1)
            let mix = min(1,max(0,homeShot ? coverage : (b-max(r,g)*0.97-1)/9))
            if mix == 0 { continue }
            let depth = (bottom-Double(j))/(footY-y+bottomH-h)
            // Each flat rises to the right. Use angle around the cylinder
            // so the facets narrow at grazing angles.
            let a = asin(u)
            let pitch = 2*Double.pi/24
            let face = floor((a-0.29*depth)/pitch)
            let normal = (face+0.5)*pitch+0.29*depth
            let key = exp(-pow((normal+0.52)/0.39,2))
            let rim = exp(-pow((normal-1.04)/0.34,2))
            let light = (0.54+0.43*key+0.52*rim+0.16*arc)*min(1,0.62+depth*0.55)
            let grain = Double((i*17713 ^ j*2833 ^ i*j*17) & 15)/5-1.5
            let colour: [Double]
            if depth < 0.34 {
                let v = (depth > 0.30 ? 5.0 : 12+11*rim+7*key)+grain
                colour = [v,v,v+2]
            } else {
                colour = [27*light+grain,66*light+grain,142*light+grain]
            }
            for k in 0..<3 {
                p[k] = UInt8(Double(p[k])*(1-mix)+colour[k]*mix)
            }
        }
    }
}
// Outer rim centres and projected axes. The front-on prototype photo gives
// glass and active display diameters of about 85% and 69% of the housing.
func plate(_ name:String, _ x:CGFloat, _ y:CGFloat, _ w:CGFloat, _ h:CGFloat, _ skew:CGFloat) -> CGImage {
    if CommandLine.arguments[1] != "--plates" {
        return load("frames/\(name).jpg")
    }
    let c = surface(1672,941)
    let path = "build/sources/\(name)"
    let image = load(FileManager.default.fileExists(atPath:path+".png") ? path+".png" : path+".jpg")
    precondition(image.width == 1672 && image.height == 941)
    c.draw(image,in:CGRect(x:0,y:0,width:1672,height:941))
    housing(c,name,x,y,w,h)
    c.translateBy(x:x,y:941-y)
    c.concatenate(CGAffineTransform(a:w,b:0,c: -w*skew,d:h,tx:0,ty:0))
    func disc(_ radius:CGFloat) -> CGRect {
        CGRect(x:-radius,y:-radius,width:2*radius,height:2*radius)
    }
    func finish(_ radius:CGFloat, _ colours:[Int]) {
        let stops = colours.map { rgb in
            CGColor(red:CGFloat(rgb>>16)/255, green:CGFloat((rgb>>8)&255)/255,
                    blue:CGFloat(rgb&255)/255, alpha:1)
        }
        let gradient = CGGradient(colorsSpace:CGColorSpaceCreateDeviceRGB(),
                                  colors:stops as CFArray,locations:nil)!
        c.saveGState()
        c.addEllipse(in:disc(radius))
        c.clip()
        c.drawLinearGradient(gradient,start:CGPoint(x:-0.85,y:0.55),
                             end:CGPoint(x:0.85,y:-0.55),options:[])
        c.restoreGState()
    }
    finish(1,[0x245ebc,0x0a2559,0x3d7ad4])
    finish(0.986,[0x4396f5,0x216aca,0x1554ac,0x2276db,0x0b408e])
    finish(0.855,[0x07080a,0x131318,0x09090b])
    finish(0.841,[0x543921,0x181619,0x090909,0x101015,0x2e2722])
    c.saveGState()
    c.addEllipse(in:disc(0.69))
    c.clip()
    c.interpolationQuality = .high
    c.draw(logo,in:disc(0.69))
    c.restoreGState()
    c.saveGState()
    c.addEllipse(in:disc(0.83))
    c.clip()
    c.setAlpha(0.09)
    finish(0.84,[0xffdea0,0xa8c2da,0x172740,0x000000,0x080807])
    c.restoreGState()
    // Narrow reflections along the curved edge of the cover glass.
    for (angle,span) in [(3.96,0.27),(0.66,0.16)] {
        for (width,alpha) in [(0.046,0.04),(0.019,0.12),(0.007,0.46)] {
            c.setLineWidth(width)
            c.setStrokeColor(red:1,green:0.85,blue:0.67,alpha:alpha)
            c.addArc(center:.zero,radius:0.818,startAngle:angle-span,
                     endAngle:angle+span,clockwise:false)
            c.strokePath()
        }
    }
    return c.makeImage()!
}
// 293 px across the four fingers, estimated 89 mm. Little finger centre x=1140.
let homeRadius = 293.0 * 65 / 89 / 2
let home = plate("home",1140-homeRadius,510,homeRadius,homeRadius*0.49,0)
let pass = plate("pass",850,340,272,214,0.04)
let pub = plate("pub",896,777,110,36,0)
if CommandLine.arguments[1] == "--plates" {
    for (name, img) in [("home",home),("pass",pass),("pub",pub)] {
        let url = URL(fileURLWithPath:"frames/\(name).jpg")
        let dest = CGImageDestinationCreateWithURL(url as CFURL,"public.jpeg" as CFString,1,nil)!
        CGImageDestinationAddImage(dest,img,[kCGImageDestinationLossyCompressionQuality:0.98] as CFDictionary)
        precondition(CGImageDestinationFinalize(dest))
    }
    exit(0)
}
let width = Int(CommandLine.arguments[1])!, height = Int(CommandLine.arguments[2])!
let canvas = surface(width,height)
let W = CGFloat(width), H = CGFloat(height)
// Keep the two faces and the whole dial together on narrow phones.
// Fall off into warm shadow below the table for the title.
func portraitDinner() -> CGImage {
    let c = surface(840,1493)
    let dark = CGColor(red:0.065,green:0.033,blue:0.022,alpha:1)
    c.setFillColor(dark)
    c.fill(CGRect(x:0,y:0,width:840,height:1493))
    c.draw(home,in:CGRect(x:-478,y:552,width:1672,height:941))
    let fade = CGGradient(colorsSpace:CGColorSpaceCreateDeviceRGB(),
                          colors:[dark,dark.copy(alpha:0)!] as CFArray,locations:nil)!
    c.drawLinearGradient(fade,start:CGPoint(x:0,y:552),end:CGPoint(x:0,y:795),options:[])
    return c.makeImage()!
}
let dinner = W < H ? portraitDinner() : home
let shots: [(CGFloat,CGFloat,CGImage,CGFloat,CGFloat,CGFloat,CGFloat)] = [
    (-1,5,dinner,W < H ? 0.5 : 0.63,0.43,1,W < H ? 1.03 : 1.13),
    (5,8,pass,0.505,0.36,1,W < H ? 1.18 : 1.36),
    (8,14,pub,0.535,0.50,1.13,1),
    (14,17,pass,0.505,0.36,W < H ? 1.23 : 1.7,1.05),
    (17,23,dinner,W < H ? 0.5 : 0.63,0.43,1,W < H ? 1.03 : 1.13)
]
// The join is one second into the same camera move.
for n in 0..<432 {
    let t = CGFloat(n)/24
    for (start,end,img,x,y,from,to) in shots where t >= start && t <= end+0.65 {
        let u = (t-start)/(end-start+0.65)
        let zoom = from+(to-from)*(0.5-0.5*cos(CGFloat.pi*u))
        let factor = max(W/CGFloat(img.width),H/CGFloat(img.height))*zoom
        let w = CGFloat(img.width)*factor, h = CGFloat(img.height)*factor
        let left = W < H ? W/2-x*w : (W-w)*x
        let a = min(1,(t-start)/0.65)
        canvas.setAlpha(a*a*(3-2*a))
        canvas.draw(img,in:CGRect(x:left,y:(H-h)*(1-y),width:w,height:h))
    }
    FileHandle.standardOutput.write(Data(bytesNoCopy:canvas.data!,count:width*height*4,deallocator:.none))
}
