outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

workspace "NetworkProject"
    architecture "x64"

    configurations {
        "Debug",
        "Release"
    }

    debugdir "%{wks.location}"

project "Server"
    location "Server"

    kind "ConsoleApp"
    staticruntime "Off"
    
    language "C++"
    cppdialect "c++20"

    systemversion "latest"

    targetdir ("bin/" .. outputdir)
    objdir ("bin-int/" .. outputdir)

    files {
        "%{prj.name}/**.h",
        "%{prj.name}/**.cpp"
    }

    includedirs {
        "vendor/SDL2/include"
    }

    libdirs {
        "vendor/SDL2/lib"
    }

    links {
        "SDL2_image.lib",
        "SDL2_net.lib",
        "SDL2_ttf.lib",
        "SDL2.lib",
        "SDL2main.lib",
        "SDL2test.lib"
    }

    postbuildcommands { 
        "{COPYFILE} %[vendor/SDL2/lib/SDL2.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_image.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_net.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_ttf.dll] %[%{!cfg.targetdir}]",
    }

    filter "configurations:Debug"
        symbols "On"

    filter "configurations:Release"
        optimize "On"


project "Client"
    location "Client"

    --kind "ConsoleApp"
    staticruntime "Off"
    
    language "C++"
    cppdialect "c++20"

    systemversion "latest"

    targetdir ("bin/" .. outputdir)
    objdir ("bin-int/" .. outputdir)

    files {
        "%{prj.name}/**.h",
        "%{prj.name}/**.cpp"
    }

    includedirs {
        "vendor/SDL2/include",
        "vendor/raylib/include",
        "vendor/raylib/include/external"
    }

    libdirs {
        "vendor/SDL2/lib",
        "vendor/raylib/lib"
    }

    links {
        "SDL2_image.lib",
        "SDL2_net.lib",
        "SDL2_ttf.lib",
        "SDL2.lib",
        "SDL2main.lib",
        "SDL2test.lib",
        "raylib.lib", 
        "opengl32",
        "kernel32",
        "user32",
        "gdi32",
        "winmm",
        "winspool",
        "comdlg32",
        "advapi32",
        "shell32",
        "ole32",
        "oleaut32",
        "uuid",
        "odbc32",
        "odbccp32"
    }

    postbuildcommands { 
        "{COPYFILE} %[vendor/SDL2/lib/SDL2.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_image.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_net.dll] %[%{!cfg.targetdir}]",
        "{COPYFILE} %[vendor/SDL2/lib/SDL2_ttf.dll] %[%{!cfg.targetdir}]",
        "{COPYDIR} %[resources] %[%{!cfg.targetdir}/resources]"
    }

    filter "configurations:Debug"
        kind "ConsoleApp"
        symbols "On"

    filter "configurations:Release"
        kind "WindowedApp"
        optimize "On"