# Đồ án PBL2: ỨNG DỤNG GIẢI THUẬT NEGAMAX VÀ CẮT TỈA ALPHA-BETA XÂY DỰNG TRÒ CHƠI CỜ CARO

Đây là đồ án thuộc học phần PBL2, tập trung vào việc nghiên cứu và ứng dụng giải thuật Negamax kết hợp kỹ thuật cắt tỉa Alpha-Beta để xây dựng hệ thống trí tuệ nhân tạo cho trò chơi cờ Caro.

Sản phẩm được phát triển bằng ngôn ngữ C++ và thư viện SFML, cung cấp hai chế độ chơi Người với Người và Người với Máy, cùng ba mức độ khó dành cho hệ thống AI.

## Video Demo

Video dưới đây giới thiệu quá trình hoạt động của chương trình, bao gồm giao diện, các chế độ chơi và khả năng xử lý của hệ thống trí tuệ nhân tạo.

https://github.com/user-attachments/assets/acaf795b-1e20-4ccd-92ec-e0dd744d7802

## Hướng dẫn cài đặt

### Yêu cầu hệ thống

- Trình biên dịch hỗ trợ C++20.
- CMake phiên bản 3.21 trở lên.
- Thư viện SFML 3 (Graphics và Audio).
- Git.

### 1. Trên Windows

**Bước 1: Cài đặt công cụ cần thiết**

- [Visual Studio 2022](https://visualstudio.microsoft.com/) (chọn gói Desktop development with C++).
- [CMake](https://cmake.org/download/).
- [Git](https://git-scm.com/).

**Bước 2: Cài đặt thư viện SFML 3**

Sử dụng vcpkg để cài đặt SFML:

```powershell
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg.exe install sfml:x64-windows-static
```

**Bước 3: Tải mã nguồn dự án**

```powershell
git clone https://github.com/Qi0912/PBL2_CaroGame
cd CaroGame
```

**Bước 4: Cấu hình và biên dịch**

Thiết lập đường dẫn đến thư mục vcpkg:

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
```

Cấu hình dự án:

```powershell
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static -DCARO_PORTABLE_WINDOWS=ON
```

Biên dịch chương trình:

```powershell
cmake --build build --config Release
```

Sau khi biên dịch thành công, chương trình được tạo tại:

```text
build/Release/caro_game.exe
```

### 2. Trên Linux

**Bước 1: Cài đặt công cụ cần thiết**

Đối với Arch Linux và các bản phân phối dựa trên Arch:

```bash
sudo pacman -S --needed base-devel cmake git sfml
```

Đối với Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential cmake git
```

Lưu ý: Cần cài đặt SFML phiên bản 3 trở lên từ nguồn phù hợp nếu kho phần mềm của hệ thống chưa cung cấp phiên bản này.

**Bước 2: Tải mã nguồn dự án**

```bash
git clone https://github.com/Qi0912/PBL2_CaroGame
cd CaroGame
```

**Bước 3: Cấu hình và biên dịch**

```bash
cmake -B build -S .
cmake --build build --config Release
```

**Bước 4: Chạy chương trình**

```bash
./build/caro_game
```

## Tài liệu đồ án

Báo cáo đồ án trình bày chi tiết quá trình phân tích, thiết kế và xây dựng chương trình, bao gồm cơ sở lý thuyết, các giải thuật trí tuệ nhân tạo, kỹ thuật tối ưu và kết quả thực nghiệm.

**[Xem báo cáo đồ án tại đây](REPORT_LINK)**

