set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

cmake_minimum_required(VERSION 3.16)
project(MyVectorProject)

set(CMAKE_CXX_STANDARD 20) # Библиотека требует C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ВКЛЮЧАЕМ AUTOMOC: критически важно для Qt!
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 1. Подключаем OpenCV из MSYS2
set(OpenCV_DIR "C:/msys64/ucrt64/lib/cmake/opencv5")
find_package(OpenCV REQUIRED)

# 2. Отключаем лишние сборки внутри библиотеки (опционально, но ускоряет сборку)
set(NV_BUILD_APPS OFF CACHE BOOL "" FORCE)
set(NV_BUILD_TESTS OFF CACHE BOOL "" FORCE)

# 3. Добавляем библиотеку как поддиректорию
add_subdirectory(neroued_vectorizer EXCLUDE_FROM_ALL)

# 4. Подключаем Qt6 (Widgets — для классического десктопного интерфейса)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# 5. Ваш исполняемый файл
add_executable(SVGConverTon 
    main.cpp 
    GUI.cpp 
    GUI.h
    CoreLogic.cpp 
    CoreLogic.h
    Vectorizer.cpp 
    Vectorizer.h
)

# 6. Линкуем. Используем правильный alias!
target_link_libraries(SVGConverTon PRIVATE 
    neroued::vectorizer
    ${OpenCV_LIBS} 
    Qt6::Widgets
    Qt6::Core
)

set_target_properties(SVGConverTon PROPERTIES WIN32_EXECUTABLE ON)