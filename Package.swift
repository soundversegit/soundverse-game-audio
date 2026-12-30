// swift-tools-version:5.9
// For iOS, macOS, tvOS and visionOS apps. Everything is built from source: no binary to trust, nothing to sign.
import PackageDescription

let package = Package(
	name: "Soundverse",
	platforms: [.iOS(.v15), .macOS(.v12), .tvOS(.v15)],
	products: [.library(name: "Soundverse", targets: ["Soundverse"])],
	targets: [
		.target(name: "CSoundverse", path: "native", exclude: ["build.sh"], sources: ["soundverse.cpp"], publicHeadersPath: ".",
			cxxSettings: [.headerSearchPath("../Source/SoundverseAudio/Public"), .define("SV_STATIC"), .unsafeFlags(["-O3"], .when(configuration: .release))]),
		.target(name: "Soundverse", dependencies: ["CSoundverse"], path: "apple/Sources/Soundverse"),
		.executableTarget(name: "scene", dependencies: ["Soundverse"], path: "apple/Sources/scene"),
	],
	cxxLanguageStandard: .cxx20
)
