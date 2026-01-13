#include <iostream>
#include <chrono>
#include <iomanip>

#include "stb_image.h"
#include "stb_image_write.h"

#include "doStuff.cpp"

int main() {
  const char* maskPath = "mask.png";
  const char* colorMaskPath = "color_mask.png";
  const char* outPath = "out.png";

  int maskWidth, maskHeight, colorMaskWidth, colorMaskHeight, maskChannels, colorMaskChannels;

  // assume mask has only two values, use 1 chanel
  uint8_t* mask = stbi_load(maskPath, &maskWidth, &maskHeight, &maskChannels, 1);
  if (mask == nullptr) {
    return 1;
  }
  // use 4 bytes - instead of 3 bytes for faster work with uint32_t
  uint8_t* colorMask = stbi_load(colorMaskPath, &colorMaskWidth, &colorMaskHeight, &colorMaskChannels, 4);
  if (colorMask == nullptr) {
    return 1;
  }
  if (maskWidth != colorMaskWidth || maskHeight != colorMaskHeight) {
    return 1;
  }

//  uint32_t* out = nullptr;
//  int testCont = 100;
//  auto a = std::chrono::high_resolution_clock::now();
//  long long total = 0;
//  for (int i = 0; i < testCont; ++i) {
//    if (out != nullptr) {
//      delete[] out;
//    }
//    out = new uint32_t[maskWidth * maskHeight]();
//    auto start = std::chrono::high_resolution_clock::now();
//    doSomeStaff(reinterpret_cast<uint32_t*>(colorMask), mask, out, maskWidth, maskHeight);
//    auto end = std::chrono::high_resolution_clock::now();
//    total += std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
//  }
//  total /= testCont;
//  std::cout << "time: " << total / 1000000 << "." << std::setfill('0') << std::setw(6) << total % 1000000;

  auto* out = new uint32_t[maskWidth * maskHeight]();
  auto start = std::chrono::high_resolution_clock::now();
  doSomeStaff(reinterpret_cast<uint32_t*>(colorMask), mask, out, maskWidth, maskHeight);
  auto end = std::chrono::high_resolution_clock::now();
  auto total = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

  std::cout << "time: " << total / 1000000 << "." << std::setfill('0') << std::setw(6) << total % 1000000;

  stbi_write_png(outPath, maskWidth, maskHeight, 4, out, maskWidth * 4);

  delete[] mask;
  delete[] colorMask;
  delete[] out;

  return 0;
}