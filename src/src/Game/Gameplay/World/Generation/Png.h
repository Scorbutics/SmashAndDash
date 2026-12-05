#pragma once
#include "Core/Utils/Png.h"

// The images of the world generator : the PNG and BMP of the engine
namespace worldgen {
	using ska::png::RgbImage;
	using ska::png::Inflate;
	using ska::png::Deflate;
	using ska::png::DecodePng;
	using ska::png::EncodePng;
	using ska::png::EncodeBmp;
	using ska::png::ReadPng;
	using ska::png::WriteFile;
}
