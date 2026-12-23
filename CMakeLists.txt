
cmake_minimum_required(VERSION 3.25)

project(NeptuneArcade
    VERSION 0.3.0
    DESCRIPTION "Neptune Arcade Gaming Console OS"
    LANGUAGES C ASM
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_executable(neptune_kernel
    kernel/main.c
    kernel/serial.c

    memory/pmm.c
    memory/vmm.c
    memory/heap.c

    cpu/cpuid.c
    cpu/gdt.c
    cpu/gdt_flush.S
    cpu/idt.c
    cpu/interrupts.c
    cpu/interrupts.S

    graphics/graphics.c
    graphics/font.c
)

set_target_properties(neptune_kernel PROPERTIES
    OUTPUT_NAME "kernel"
    SUFFIX ".elf"
)

target_include_directories(neptune_kernel PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/vendor/limine-protocol/include
)

target_compile_options(neptune_kernel PRIVATE
    -ffreestanding
    -fno-stack-protector
    -fno-stack-check
    -fno-pic
    -fno-pie
    -fno-builtin
    -fno-unwind-tables
    -fno-asynchronous-unwind-tables

    -m64
    -mcmodel=kernel
    -mno-red-zone
    -mno-mmx
    -mno-sse
    -mno-sse2

    -Wall
    -Wextra
)

target_link_options(neptune_kernel PRIVATE
    -nostdlib
    -static
    -fuse-ld=lld

    -Wl,-T,${CMAKE_SOURCE_DIR}/linker.ld
    -Wl,-z,max-page-size=0x1000
    -Wl,--build-id=none
)

set_property(TARGET neptune_kernel APPEND PROPERTY
    LINK_DEPENDS ${CMAKE_SOURCE_DIR}/linker.ld
)
