#include "WallpaperEngine/Data/Parsers/ProjectParser.h"
#include "WallpaperEngine/Data/Parsers/EffectParser.h"
#include "WallpaperEngine/Data/Model/Effect.h"
#include "WallpaperEngine/Data/Model/Material.h"
#include "WallpaperEngine/Data/Model/StillImage.h"
#include "WallpaperEngine/Data/Parsers/ObjectParser.h"
#include "WallpaperEngine/Data/Parsers/PropertyParser.h"
#include "WallpaperEngine/Data/Model/Property.h"
#include "WallpaperEngine/Data/Model/Project.h"
#include "WallpaperEngine/Data/Model/Wallpaper.h"
#include "WallpaperEngine/Render/Shaders/TexCoordCompatibility.h"
#include "WallpaperEngine/Render/Shaders/GLSLContext.h"
#include <iostream>
#include <stdexcept>
using WallpaperEngine::Data::JSON::JSON;
using namespace WallpaperEngine::Data::Model;
using WallpaperEngine::Data::Parsers::ObjectParser;
static void check(bool ok) { if (!ok) throw std::runtime_error("Scene parser regression"); }
static void checkEffectJson() {
    auto load = [](const std::string& source) {
        auto files = std::make_unique<WallpaperEngine::FileSystem::Container>();
        files->getVFS().add("effect.json", source);
        Project project{};
        project.assetLocator = std::make_unique<WallpaperEngine::Assets::AssetLocator>(std::move(files));
        return WallpaperEngine::Data::Parsers::EffectParser::load(project, "effect.json");
    };
    check(load(R"({"name":"plain","passes":[]})")->name == "plain");
    auto effect = load(R"({
        "name": "quoted \",] and ,} and \\",
        "dependencies": ["first.frag", "last.vert",
        ],
        "passes": [{"target": "buffer",},],
    })");
    check(effect->name == "quoted \",] and ,} and \\");
    check(effect->dependencies == std::vector<std::string>{"first.frag", "last.vert"});
    check(effect->passes.size() == 1 && effect->passes.front()->target == "buffer");
    for (auto invalid : {R"({"passes":[,]})", R"({"passes":[{},,]})", R"({"passes":[{,}]})",
                         R"({"passes":[],"name":,})", R"({"passes":[] "name":"missing comma"})"}) {
        try { load(invalid); }
        catch (const JSON::parse_error&) { continue; }
        throw std::runtime_error("Accepted malformed effect JSON");
    }
}

static void checkLocalImages() {
    using namespace std::string_literals;
    const auto png = "\x89PNG\r\n\x1a\n\0\0\0\rIHDR\0\0\0\1\0\0\0\1\x08\x02\0\0\0\0\0\0\0"s;
    const auto idat = "\0\0\0\1IDAT"s;
    const auto jpeg = "\xff\xd8\xff\xe0\0\x04JF\xff\xda"s;
    auto native = [](const std::string& media, const std::string& bytes, bool local=true, std::string edit={}) {
        auto filesystem = std::make_unique<WallpaperEngine::FileSystem::Container>();
        // Literal legacy wrapper guards compatibility independently of the current importer.
        auto html = "<!doctype html><meta charset='utf-8'><style>html,body{margin:0;width:100%;height:100%;overflow:hidden;background:#000}img{display:block;width:100%;height:100%;object-fit:cover}</style><img draggable='false' src='" + media + "'>";
        if (edit == "script") html += "<script></script>";
        if (edit == "source") html.replace(html.find(media), media.size(), "media.jpg");
        filesystem->getVFS().add("index.html", html);
        filesystem->getVFS().add(media, bytes);
        JSON meta = {{"type","web"},{"title","Local image"},{"file","index.html"},{"preview","preview.png"},
                     {"lab_media_kind","image"},{"lab_media_file",media},{"lab_width",1},{"lab_height",1}};
        if (local) meta["lab_origin"] = "local";
        auto project = WallpaperEngine::Data::Parsers::ProjectParser::parse(meta,
            std::make_unique<WallpaperEngine::Assets::AssetLocator>(std::move(filesystem)));
        if (project->wallpaper->is<Web>()) {
            check(project->wallpaper->filename == "index.html");
            return false;
        }
        check(project->wallpaper->is<StillImage>() && project->wallpaper->filename == media);
        return true;
    };
    check(StillImage::supportedSize(7680,4320) && !StillImage::supportedSize(16384,16384));
    check(native("media.png", png + idat));
    check(native("media.jpg", jpeg));
    check(native("media.jpeg", jpeg));
    check(!native("media.png", png + "\0\0\0\x08" "acTL"s + std::string(12, '\0') + idat));
    check(!native("media.jpg", "\xff\xd8\xff\xe1\0\x06Exif\xff\xda"s));
    check(!native("media.png", png + "\0\0\0\0iCCP\0\0\0\0"s + idat));
    check(!native("media.png", png + "\0\0\0\0eXIf\0\0\0\0"s + idat));
    check(!native("media.gif", "GIF89a"));
    check(!native("media.webp", "RIFF"));
    check(!native("media.avif", "ftypavis"));
    check(!native("media.png", "GIF89a"));
    check(!native("media.png", png));
    check(!native("media.png", png + idat, false));
    check(!native("media.png", png + idat, true, "script"));
    check(!native("media.png", png + idat, true, "source"));
    check(!native("../media.png", png + idat));
}
int main() {
    checkEffectJson();
    checkLocalImages();
    Project project {};
    JSON object = {{"id",1},{"name","Text"},{"text",""},{"size","2 2"},{"padding","32.00000 16.00000"},{"visible",false}};
    auto parsed = ObjectParser::parse(object, project);
    auto* text = dynamic_cast<Text*>(parsed.get());
    check(text && text->padding == glm::vec2(32,16));
    object["padding"] = 12;
    parsed = ObjectParser::parse(object, project);
    check(dynamic_cast<Text*>(parsed.get())->padding == glm::vec2(12));
    object.erase("padding");
    parsed = ObjectParser::parse(object, project);
    check(dynamic_cast<Text*>(parsed.get())->padding == glm::vec2(0));
    // Legacy scene serializers leave null slots for every unrelated object type.
    object["particle"] = nullptr; object["image"] = nullptr; object["model"] = nullptr;
    parsed = ObjectParser::parse(object, project);check(dynamic_cast<Text*>(parsed.get()) != nullptr);
    auto input = WallpaperEngine::Data::Parsers::PropertyParser::parse(JSON{{"type","textinput"},{"text","City"}}, "city");
    check(input && input->getString().empty());
    input = WallpaperEngine::Data::Parsers::PropertyParser::parse(JSON{{"type","textinput"},{"value","Paris"}}, "city");check(input->getString()=="Paris");
    JSON soundObject={{"id",2},{"name","Playlist"},{"sound",JSON::array({"one.ogg","two.ogg"})},{"startsilent",true},{"playbackmode","single"},{"volume",{{"value",.35}}}};
    parsed=ObjectParser::parse(soundObject,project);auto* sound=dynamic_cast<Sound*>(parsed.get());check(sound&&sound->startSilent&&sound->sounds.size()==2&&std::abs(sound->volume->value->getFloat()-.35f)<.001f);
    // Invalid optional metadata must throw to the renderer's error boundary.
    object["pointless"] = "invalid";
    bool caught = false;
    try { (void)object.optional("pointless", 0); }
    catch (const std::exception&) { caught = true; }
    check(caught);
    using namespace WallpaperEngine::Render::Shaders;
    const std::string fragment = R"(
#version 330
#define varying in
varying vec4 v_TexCoord;
uniform vec2 u_offset;
out vec4 color;
void main() {
    vec2 uv = ((v_TexCoord * 2.0 - 1.0 - u_offset) + 1.0) / 2.0;
    vec2 explicitUV = v_TexCoord.zw + u_offset;
    vec4 wide = v_TexCoord * 2.0;
    color = vec4(uv, explicitUV) + wide;
})";
    auto converted = narrowTexCoordExpressions(fragment);
    check(converted.find("v_TexCoord.xy * 2.0") != std::string::npos);
    check(converted.find("v_TexCoord.zw + u_offset") != std::string::npos);
    check(converted.find("vec4 wide = v_TexCoord * 2.0") != std::string::npos);
    check(narrowTexCoordExpressions(converted) == converted);
    const std::string vertex = R"(#version 330
out vec4 v_TexCoord;
void main() { v_TexCoord = vec4(0.5); gl_Position = vec4(0,0,0,1); })";
    const auto compiled = GLSLContext::get().toGlsl(vertex, converted);
    check(!compiled.first.empty() && !compiled.second.empty());
    const std::string narrow = "varying vec2 v_TexCoord; vec2 uv = v_TexCoord;";
    check(narrowTexCoordExpressions(narrow) == narrow);
    std::cout << "Local image routing, vector/uniform/default padding and recoverable type errors passed\n";
}
