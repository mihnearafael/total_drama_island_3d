#!/usr/bin/env python3
"""List every source, header and shader of GameEngine in the Visual Studio project and in its filters (the folders shown in the IDE)."""
import pathlib, re, uuid
GAME = pathlib.Path(__file__).resolve().parent.parent / "GameEngine"
rel = lambda p: str(p.relative_to(GAME)).replace("/", "\\")
IMGUI = GAME / "Dependencies/Include/imgui"
compile_ = sorted((GAME / "Source").rglob("*.cpp"), key=lambda p: rel(p).lower()) + sorted(IMGUI.glob("*.cpp"))
include = sorted((GAME / "Source").rglob("*.hpp"), key=lambda p: rel(p).lower()) + sorted(IMGUI.glob("*.h"))
shaders = sorted((GAME / "Source/Shaders/GLSL").glob("*.*"))


def read(path):
    return path.read_bytes().decode("utf-8-sig").replace("\r\n", "\n")


def write(path, text):
    data = b"\xef\xbb\xbf" + text.replace("\n", "\r\n").encode("utf8")
    if path.read_bytes() != data: path.write_bytes(data); print("updated", path.name)


# the project: one ItemGroup for each kind of file
path = GAME / "GameEngine.vcxproj"
s = read(path)
for kind, files, first in (("ClCompile", compile_, r"Source\Camera"), ("ClInclude", include, r"Source\Camera"), ("None", shaders, r"Source\Shaders\GLSL")):
    pattern = re.compile(r'  <ItemGroup>\n(?:    <%s Include="(?:Source|Dependencies)[^\n]*\n)+  </ItemGroup>\n' % kind)
    assert len(pattern.findall(s)) == 1, kind
    group = "  <ItemGroup>\n" + "".join(f'    <{kind} Include="{rel(f)}" />\n' for f in files) + "  </ItemGroup>\n"
    s = pattern.sub(lambda m: group, s)
write(path, s)

# the filters: the same files, each with its folder
path = GAME / "GameEngine.vcxproj.filters"
s = read(path)
old_ids = dict(re.findall(r'<Filter Include="([^"]+)">\s*<UniqueIdentifier>(\{[^}]+\})', s))
folder = lambda f: "ImGui" if f.parent == IMGUI else rel(f.parent)
folders = sorted({folder(f) for f in compile_ + include + shaders} | set(old_ids) | {"Source"})
extensions = dict(re.findall(r'<Filter Include="([^"]+)">\s*<UniqueIdentifier>[^<]+</UniqueIdentifier>\s*<Extensions>([^<]+)</Extensions>', s))
out = '<?xml version="1.0" encoding="utf-8"?>\n<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">\n  <ItemGroup>\n'
for name in folders:
    guid = old_ids.get(name) or "{%s}" % uuid.uuid5(uuid.NAMESPACE_URL, name)
    out += f'    <Filter Include="{name}">\n      <UniqueIdentifier>{guid}</UniqueIdentifier>\n'
    if name in extensions: out += f"      <Extensions>{extensions[name]}</Extensions>\n"
    out += "    </Filter>\n"
out += "  </ItemGroup>\n"
for kind, files in (("ClCompile", compile_), ("ClInclude", include), ("None", shaders)):
    out += "  <ItemGroup>\n" + "".join(f'    <{kind} Include="{rel(f)}">\n      <Filter>{folder(f)}</Filter>\n    </{kind}>\n' for f in files) + "  </ItemGroup>\n"
out += '  <ItemGroup>\n    <None Include="Resources\\Models\\**\\*">\n      <Filter>Resources\\Models</Filter>\n    </None>\n    <None Include="Resources\\Textures\\**\\*">\n      <Filter>Resources\\Textures</Filter>\n    </None>\n  </ItemGroup>\n'
write(path, out + "</Project>")
