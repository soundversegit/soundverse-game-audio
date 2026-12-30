// The engine for Swift. start() plays through AVAudioEngine; render() is there for a game that mixes its own sound.
//     let sound = try Soundverse(); try sound.start()
//     sound.play("Crash", at: SIMD3(6, 3, 0))
import AVFoundation
import CSoundverse

public final class Soundverse {
	public enum Trouble: Error { case noMemory, needsKey(String) }
	public enum Bus: Int32 { case world, music, effects, speech }
	public enum Kind: Int32 { case effect, music, song }
	public enum State: Int32 { case none, waiting, ready, failed, locked }
	public struct Request { public let id: UInt32, method, path, body: String }
	public typealias Place = SIMD3<Float>

	let e: OpaquePointer
	public let rate: Double
	private var engine: AVAudioEngine?

	public init(rate: Double = 48000) throws { guard let e = sv_create(Float(rate)) else { throw Trouble.noMemory }; self.e = e; self.rate = rate }
	deinit { engine?.stop(); sv_destroy(e) }

	/// Plays through the speaker or the headphones, on its own audio engine or on yours.
	@discardableResult public func start(on mine: AVAudioEngine? = nil) throws -> AVAudioSourceNode {
		let out = mine ?? AVAudioEngine(), e = self.e
		let node = AVAudioSourceNode(format: AVAudioFormat(standardFormatWithSampleRate: rate, channels: 2)!) { _, _, frames, list in
			let b = UnsafeMutableAudioBufferListPointer(list)
			sv_render_split(e, b[0].mData?.assumingMemoryBound(to: Float.self), b[1].mData?.assumingMemoryBound(to: Float.self), Int32(frames)); return noErr
		}
		out.attach(node); out.connect(node, to: out.mainMixerNode, format: nil)
		if mine == nil { try out.start() }
		engine = out; return node
	}
	public func stop() { engine?.stop(); engine = nil }
	/// Left, right, left, right ... on a sound thread of your own.
	public func render(_ stereo: UnsafeMutablePointer<Float>, frames: Int) { sv_render(e, stereo, Int32(frames)) }

	public static let instruments = (0 ..< sv_instrument_count()).map { String(cString: sv_instrument_name($0)) }
	public static let sounds = (0 ..< sv_sound_count()).map { String(cString: sv_sound_name($0)) }
	public static let scales = (0 ..< sv_scale_count()).map { String(cString: sv_scale_name($0)) }

	/// Once a frame.
	public func tick(_ seconds: Float) { sv_tick(e, seconds) }
	public func ears(at p: Place, right r: Place, velocity v: Place = .zero) { sv_ears(e, p.x, p.y, p.z, r.x, r.y, r.z, v.x, v.y, v.z) }
	public func volume(_ bus: Bus, _ gain: Float) { sv_volume(e, bus.rawValue, gain) }

	public func add(wav: Data) -> Int32 { wav.withUnsafeBytes { sv_add_wav(e, $0.bindMemory(to: UInt8.self).baseAddress, UInt32(wav.count)) } }
	static func how(_ gain: Float, _ at: Place?, _ velocity: Place, _ loop: Bool, _ pitch: Float) -> sv_how {
		var h = sv_how(); sv_how_default(&h); h.gain = gain; h.pitch = pitch; h.loop = loop ? 1 : 0
		if let at { h.placed = 1; h.x = at.x; h.y = at.y; h.z = at.z; h.vx = velocity.x; h.vy = velocity.y; h.vz = velocity.z }
		return h
	}
	/// A free sound by name. Any other name throws, and says what it takes.
	@discardableResult public func play(_ name: String, gain: Float = 1, at: Place? = nil, velocity: Place = .zero, pitch: Float = 1) throws -> UInt32 {
		let i = sv_named(name); guard i >= 0 else { throw Trouble.needsKey(name + " " + String(cString: sv_why(name))) }
		return play(sound: i, gain: gain, at: at, velocity: velocity, pitch: pitch)
	}
	@discardableResult public func play(sound: Int32, gain: Float = 1, at: Place? = nil, velocity: Place = .zero, loop: Bool = false, pitch: Float = 1) -> UInt32 { var h = Self.how(gain, at, velocity, loop, pitch); return sv_play(e, sound, &h) }
	public func isPlaying(_ s: UInt32) -> Bool { sv_is_playing(e, s) != 0 }
	public func move(_ s: UInt32, to p: Place, velocity v: Place = .zero) { sv_move(e, s, p.x, p.y, p.z, v.x, v.y, v.z) }
	public func change(_ s: UInt32, gain: Float, pitch: Float = 1) { sv_change(e, s, gain, pitch) }
	public func stop(_ s: UInt32, fade: Float = 0.02) { sv_stop(e, s, fade) }

	public static func note(_ instrument: Int32, root: Int32, scale: Int32, octave: Int32 = 0, degree: Int32) -> Int32 { sv_note(instrument, root, scale, octave, degree) }
	/// A pair of hands; nil = all are taken. Open them while loading.
	public func openPlayer(_ instrument: Int32, root: Int32 = 0, scale: Int32 = 0) -> Int32? { let p = sv_open_player(e); guard p >= 0 else { return nil }; sv_set_player(e, p, instrument, root, scale); return p }
	public func place(_ player: Int32, at p: Place) { sv_place_player(e, player, p.x, p.y, p.z) }
	@discardableResult public func press(_ player: Int32, key: Int32, midi: Int32, strength: Float = 0.8, delay: Float = 0) -> Bool { sv_press(e, player, key, midi, strength, delay) != 0 }
	public func release(_ player: Int32, key: Int32, delay: Float = 0) { sv_release(e, player, key, delay) }
	public func bend(_ player: Int32, _ semitones: Float) { sv_bend(e, player, semitones) }
	public func breath(_ player: Int32, _ amount: Float) { sv_breath(e, player, amount) }
	public func pedal(_ player: Int32, _ down: Bool) { sv_pedal(e, player, down ? 1 : 0) }
	public func close(_ player: Int32, ring: Float = 6) { sv_close_player(e, player, ring) }

	/// A sound made to order by Soundverse, through your relay. Ask early, play later.
	public func make(_ text: String, kind: Kind = .effect, seconds: Float = 0, lyrics: String? = nil, variant: Int32 = 1) -> Int32 { sv_make(e, kind.rawValue, text, lyrics, seconds, variant) }
	public func state(_ made: Int32) -> State { State(rawValue: sv_made_state(e, made)) ?? .none }
	public func why(_ made: Int32) -> String { String(cString: sv_made_why(e, made)) }
	public func link(_ made: Int32) -> String { String(cString: sv_made_link(e, made)) }
	@discardableResult public func play(made: Int32, gain: Float = 1, at: Place? = nil, standIn: Int32 = -1) -> UInt32 { var h = Self.how(gain, at, .zero, false, 1); return sv_play_made(e, made, &h, standIn) }
	/// What to ask your relay now. After every tick.
	public func requests() -> [Request] { var out: [Request] = []; while case let id = sv_next_request(e), id != 0 { out.append(Request(id: id, method: String(cString: sv_request_method(e)), path: String(cString: sv_request_path(e)), body: String(cString: sv_request_body(e)))) }; return out }
	public func answer(_ request: UInt32, status: Int32, body: Data) { body.withUnsafeBytes { sv_answer(e, request, status, $0.bindMemory(to: UInt8.self).baseAddress, UInt32(body.count)) } }
	public var lost: UInt32 { sv_lost(e) }
	public var peak: Float { sv_peak(e) }
}
