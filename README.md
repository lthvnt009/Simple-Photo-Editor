Photo Editor - Trình chỉnh sửa ảnh đơn giản
Đây là một ứng dụng chỉnh sửa ảnh đơn giản được xây dựng bằng C++, Qt6 và OpenCV.

Tính năng
Trình duyệt thư mục để chọn ảnh.

Hiển thị ảnh dưới dạng thumbnail.

Cắt ảnh (tự do, theo tỷ lệ cố định, tùy chỉnh).

Gộp nhiều ảnh (kéo thả, di chuyển, thay đổi thứ tự lớp).

Thay đổi kích thước ảnh (resize).

Lật và xoay ảnh.

Lưu lại thư mục làm việc cuối cùng.

Xuất ảnh ra định dạng PNG hoặc JPEG.

Yêu cầu hệ thống
Windows 64-bit

CMake (phiên bản 3.16 trở lên)

Trình biên dịch C++ hỗ trợ C++17 (ví dụ: MSVC trong Visual Studio 2019/2022)

Qt6 (phiên bản 6.2 trở lên)

OpenCV (phiên bản 4.5 trở lên)

Hướng dẫn cài đặt và biên dịch
1. Cài đặt các công cụ cần thiết
Visual Studio: Cài đặt Visual Studio với "Desktop development with C++".

CMake: Tải và cài đặt từ trang chủ CMake. Đảm bảo thêm CMake vào biến môi trường PATH.

Qt6: Cài đặt Qt6 thông qua Qt Online Installer. Khi cài đặt, chọn các components: MSVC 2019 64-bit hoặc mới hơn, và Qt 6.x.x (Core, GUI, Widgets, Concurrent).

OpenCV: Tải bản pre-built cho Windows từ trang chủ OpenCV. Giải nén vào một thư mục (ví dụ C:/libs/opencv).

2. Thiết lập biến môi trường
Bạn cần thiết lập các biến môi trường để CMake có thể tìm thấy Qt6 và OpenCV.

QT_DIR: Trỏ đến thư mục cài đặt Qt. Ví dụ: C:/Qt/6.5.0/msvc2019_64.

OpenCV_DIR: Trỏ đến thư mục build của OpenCV. Ví dụ: C:/libs/opencv/build.

Thêm đường dẫn đến các file DLL của Qt và OpenCV vào biến môi trường PATH:

%QT_DIR%/bin

%OpenCV_DIR%/x64/vc15/bin (hoặc vc16, vc17 tùy phiên bản)

3. Biên dịch bằng Visual Studio Code
Mở Visual Studio Code.

Cài đặt các extension: C/C++ và CMake Tools của Microsoft.

Mở thư mục gốc của dự án (PhotoEditor).

VSCode sẽ tự động phát hiện CMakeLists.txt. Chọn một Kit (bộ công cụ) biên dịch, ví dụ: Visual Studio Community 2022 Release - amd64.

Nhấn F7 hoặc click vào nút Build ở thanh trạng thái dưới cùng để biên dịch dự án.

Sau khi biên dịch thành công, nhấn Ctrl+F5 hoặc click nút Run để chạy ứng dụng.

File thực thi sẽ được tạo trong thư mục build/src/Debug/ (hoặc Release/).