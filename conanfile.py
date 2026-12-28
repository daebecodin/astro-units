from pathlib import Path

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, cmake_layout
from conan.tools.files import copy


class AstroUnits(ConanFile):
    name = "astro-units"
    version = "0.1.0"
    description = "Header-only C++23 library for physical units in astronomy"
    license = "MIT"
    url = "https://github.com/daebecodin/astro-units"
    package_type = "header-library"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"
    exports_sources = "CMakeLists.txt", "LICENSE", "include/*", "tests/*"

    def build_requirements(self):
        self.test_requires("gtest/1.17.0")

    def validate(self):
        check_min_cppstd(self, 23)

    def layout(self):
        cmake_layout(self)

    def build(self):
        # The library has nothing to compile. This only builds and runs the tests.
        if not self.conf.get("tools.build:skip_test", default=False, check_type=bool):
            cmake = CMake(self)
            cmake.configure()
            cmake.build()
            cmake.ctest(["--output-on-failure"])

    def package(self):
        source = Path(self.source_folder)
        package = Path(self.package_folder)
        copy(self, "LICENSE", source, package / "licenses")
        copy(self, "*.h", source / "include", package / "include")

    def package_id(self):
        # The headers are the same for every compiler and platform.
        self.info.clear()

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "astro_units")
        self.cpp_info.set_property("cmake_target_name", "astro_units")
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
