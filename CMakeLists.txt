cmake_minimum_required(VERSION 3.16)
project(PhotoEditor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tự động xử lý moc, uic, rcc
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Tìm kiếm gói Qt6
# Đảm bảo biến môi trường QT_DIR đã được thiết lập, hoặc Qt được thêm vào PATH
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Concurrent)

# --- TÌM KIẾM GÓI OPENCV ---
# CÓ 2 CÁCH ĐỂ CẤU HÌNH:

# CÁCH 1: (Khuyến khích) Bỏ dấu '#' ở dòng dưới và điền đúng đường dẫn đến
# thư mục build của OpenCV trên máy bạn.
# Ví dụ: set(OpenCV_DIR "C:/opencv/build")

set(OpenCV_DIR "C:/opencv/build")

# CÁCH 2: Thiết lập biến môi trường hệ thống tên là `OpenCV_DIR` và trỏ nó
# đến thư mục build của OpenCV (ví dụ: C:\opencv\build).

find_package(OpenCV REQUIRED)
# -----------------------------

# Thêm các file thực thi
add_executable(PhotoEditor
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ImageProcessor.h
    src/ImageProcessor.cpp
    src/PhotoEditorView.h
    src/PhotoEditorView.cpp
    src/MergePanel.h
    src/MergePanel.cpp
    src/IconFactory.h
)

# Liên kết với các thư viện
target_link_libraries(PhotoEditor PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Concurrent
    ${OpenCV_LIBS}
)

# Cấu hình cho Windows
if(WIN32)
    # Thêm định nghĩa để loại bỏ cửa sổ console khi chạy
    target_compile_definitions(PhotoEditor PRIVATE WIN32_LEAN_AND_MEAN)
    set_target_properties(PhotoEditor PROPERTIES WIN32_EXECUTABLE ON)
endif()
