from conan import ConanFile
from conan.tools.cmake import cmake_layout, CMakeToolchain, CMake
from conan.tools.files import copy

class ConanApplication(ConanFile):
    name = "spiffing"
    package_type = "library"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"
    exports_sources = "CMakeLists.txt", "src/*", "include/*", "tests/*", "*.asn", "*.cc"
    
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
        "with_tests": [True, False]
    }
    default_options = {
        "shared": False,
        "fPIC": True,
        "with_tests": False
    }

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.user_presets_path = False
        tc.variables["SPIFFING_BUILD_TESTS"] = bool(self.options.with_tests)
        tc.generate()

    def build_requirements(self):
        requirements = self.conan_data.get('build_requirements', [])
        for requirement in requirements:
            self.tool_requires(requirement)

    def requirements(self):
        requirements = self.conan_data.get('requirements', [])
        for requirement in requirements:
            self.requires(requirement)
        if self.options.with_tests:
            test_requirements = self.conan_data.get('test-requirements', [])
            for requirement in test_requirements:
                self.requires(requirement)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()
        copy(self, "*.h", src=self.source_folder, dst=self.package_folder, keep_path=True)

    def package_info(self):
        self.cpp_info.names["cmake_find_package"] = "spiffing"
        self.cpp_info.names["cmake_find_package_multi"] = "spiffing"
        self.cpp_info.set_property("cmake_target_name", "spiffing::spiffing")
        self.cpp_info.libs = ["spiffing", "spiffing-asn"]
        self.cpp_info.includedirs = ["include"]
