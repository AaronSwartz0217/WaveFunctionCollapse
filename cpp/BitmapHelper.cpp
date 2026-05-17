#include "BitmapHelper.h"
#include <windows.h>
#include <gdiplus.h>
#include <stdexcept>

#pragma comment(lib, "gdiplus.lib")

namespace BitmapHelper {

std::vector<int> LoadBitmap(const std::string& filename, int& width, int& height) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);
    
    Gdiplus::Bitmap* bitmap = Gdiplus::Bitmap::FromFile(std::wstring(filename.begin(), filename.end()).c_str());
    if (!bitmap) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        throw std::runtime_error("Failed to load bitmap: " + filename);
    }
    
    width = bitmap->GetWidth();
    height = bitmap->GetHeight();
    std::vector<int> result(width * height);
    
    Gdiplus::BitmapData bitmapData;
    Gdiplus::Rect rect(0, 0, width, height);
    bitmap->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bitmapData);
    
    BYTE* pBuffer = (BYTE*)bitmapData.Scan0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = x + y * width;
            BYTE* pixel = pBuffer + y * bitmapData.Stride + x * 4;
            result[idx] = (pixel[3] << 24) | (pixel[2] << 16) | (pixel[1] << 8) | pixel[0];
        }
    }
    
    bitmap->UnlockBits(&bitmapData);
    delete bitmap;
    Gdiplus::GdiplusShutdown(gdiplusToken);
    
    return result;
}

void SaveBitmap(const std::vector<int>& data, int width, int height, const std::string& filename) {
    if (width <= 0 || height <= 0 || (int)data.size() != width * height) {
        throw std::runtime_error("Invalid bitmap dimensions");
    }
    
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);
    
    Gdiplus::Bitmap* bitmap = new Gdiplus::Bitmap(width, height, PixelFormat32bppARGB);
    Gdiplus::BitmapData bitmapData;
    Gdiplus::Rect rect(0, 0, width, height);
    
    bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bitmapData);
    
    BYTE* pBuffer = (BYTE*)bitmapData.Scan0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = x + y * width;
            BYTE* pixel = pBuffer + y * bitmapData.Stride + x * 4;
            int argb = data[idx];
            pixel[0] = argb & 0xff;         // B
            pixel[1] = (argb >> 8) & 0xff;  // G
            pixel[2] = (argb >> 16) & 0xff; // R
            pixel[3] = (argb >> 24) & 0xff; // A
        }
    }
    
    bitmap->UnlockBits(&bitmapData);
    
    CLSID clsid;
    GetEncoderClsid(L"image/png", &clsid);
    bitmap->Save(std::wstring(filename.begin(), filename.end()).c_str(), &clsid, nullptr);
    
    delete bitmap;
    Gdiplus::GdiplusShutdown(gdiplusToken);
}

int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;
    Gdiplus::ImageCodecInfo* pImageCodecInfo = nullptr;
    
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    
    pImageCodecInfo = (Gdiplus::ImageCodecInfo*)(malloc(size));
    if (pImageCodecInfo == nullptr) return -1;
    
    GetImageEncoders(num, size, pImageCodecInfo);
    
    for (UINT j = 0; j < num; j++) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return j;
        }
    }
    
    free(pImageCodecInfo);
    return -1;
}

} // namespace BitmapHelper