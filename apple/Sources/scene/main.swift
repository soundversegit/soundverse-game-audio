// The scene through the Swift wrapper. scene <scene.txt> <out.f32>
import Foundation
import Soundverse

let args = CommandLine.arguments, s = try Soundverse()
var names: [String: UInt32] = [:], out = Data(), block = 0, bad: [String] = [], buf = [Float](repeating: 0, count: 256)
reading: for line in try String(contentsOfFile: args[1], encoding: .utf8).split(separator: "\n") where !line.hasPrefix("#") {
	let a = line.split(separator: " ").map(String.init), what = a[1]
	func f(_ i: Int) -> Float { Float(a[i])! }
	func n(_ i: Int) -> Int32 { Int32(a[i])! }
	func at(_ i: Int) -> Soundverse.Place { .init(f(i), f(i + 1), f(i + 2)) }
	func p() -> Int32 { Int32(names[a[2]]!) }
	while block < Int(a[0])! { s.tick(128 / 48000); buf.withUnsafeMutableBufferPointer { s.render($0.baseAddress!, frames: 128) }; buf.withUnsafeBytes { out.append(contentsOf: $0) }; block += 1 }
	switch what {
	case "end": break reading
	case "ears": s.ears(at: at(2), right: at(5))
	case "play": names[a[2]] = try a.count > 5 ? s.play(a[3], gain: f(4), at: at(5), velocity: at(8)) : s.play(a[3], gain: f(4))
	case "player": names[a[2]] = UInt32(s.openPlayer(n(3), root: n(4), scale: n(5))!)
	case "place": s.place(p(), at: at(3))
	case "press": if !s.press(p(), key: n(3), midi: n(4), strength: f(5), delay: f(6)) { bad.append("not pressed") }
	case "release": s.release(p(), key: n(3), delay: f(4))
	case "bend": s.bend(p(), f(3))
	case "breath": s.breath(p(), f(3))
	case "move": s.move(names[a[2]]!, to: at(3), velocity: at(6))
	case "change": s.change(names[a[2]]!, gain: f(3), pitch: f(4))
	case "stop": s.stop(names[a[2]]!, fade: f(3))
	case "volume": s.volume(.init(rawValue: n(2))!, f(3))
	default: fatalError("what is \(what)")
	}
}
try out.write(to: URL(fileURLWithPath: args[2]))
do { try s.play("Dragon"); bad.append("Dragon is not free") } catch Soundverse.Trouble.needsKey(let why) { if !why.contains("API key") { bad.append(why) } }
print("blocks \(block) lost \(s.lost) bad \(bad)"); exit(Int32(bad.count))
