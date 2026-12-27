#include "writeReport.h"
#include "conf/config.h"

#include <cmath>
#include <limits>
#include <sstream>

using namespace NIBR;

extern const unsigned char REPORT_PAGE[];       // src/report/report.html, see CMakeLists.txt

std::string quoteJson(const std::string& text)
{
    std::ostringstream out;
    out << '"';
    for (unsigned char c : text) {
        if      ((c == '"') || (c == '\\')) out << '\\' << c;
        else if ((c < 32)   || (c == '<'))  out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << int(c) << std::dec;     // "<" could end the script element
        else                                out << c;
    }
    out << '"';
    return out.str();
}

namespace {

    using Report = NIBR::TractogramReport;

    // Reports can be shared, so they don't have the names of the folders
    std::string getName(const std::string& path)
    {
        const std::size_t pos = path.find_last_of("/\\");
        return (pos == std::string::npos) ? path : path.substr(pos + 1);
    }

    std::string removeFolders(const std::string& text)
    {
        std::string out, word;
        for (char c : text) {
            if ((c != '"') && (c != ',') && (c != '=') && !std::isspace((unsigned char)c)) {word += c; continue;}
            out += getName(word) + c;
            word = "";
        }
        return out + getName(word);
    }

    // Makes "[a,b,...]" or "{a,b,...}"
    template<typename List, typename Write>
    std::string join(const List& list, const std::string& brackets, Write write)
    {
        std::string out(1, brackets[0]);
        for (const auto& item : list) out += ((out.size() > 1) ? "," : "") + write(item);
        return out + brackets[1];
    }

    std::string number(double value)
    {
        std::ostringstream out;
        out << std::setprecision(9) << value;
        return out.str();
    }

    std::string writeMetrics(const Report& report, const std::string& tractogram, const Report::Options& options)
    {
        std::ostringstream out;
        const auto& all = report.lengths.at("all");

        out << "{\"Trekker version\":" << quoteJson(TREKKER_EXE_STRING) << ",\"file\":" << quoteJson(getName(tractogram)) << ",\"surface\":" << (report.hasHarp ? quoteJson(getName(options.harp)) : "null") << ",\"total\":" << all.count;

        out << ",\"length\":" << join(report.lengths, "{}", [](const auto& l) {
            const auto& s = l.second;
            return quoteJson(l.first) + ":" + ((s.count == 0) ? "null" : "{\"count\":" + std::to_string(s.count) + ",\"mean\":" + number(s.mean) + ",\"median\":" + number(s.median) + ",\"below10mm\":" + number(s.below10mm) + ",\"longest\":" + number(s.longest) + "}");
        });

        out << ",\"histogram\":{\"width\":" << number(report.histogramWidth) << ",\"groups\":{";
        bool isFirst = true;
        for (const auto& l : report.lengths) {
            if (report.hasHarp && (l.first == "all")) continue;
            out << (isFirst ? "" : ",") << quoteJson(l.first) << ":" << join(l.second.histogram, "[]", [](std::size_t n) {return std::to_string(n);});
            isFirst = false;
        }
        out << "}}";

        out << ",\"harp\":" << join(report.harpCounts, "[]", [](const auto& h) {
            return "{\"label\":[" + std::to_string(h.label[0]) + "," + std::to_string(h.label[1]) + "],\"name\":" + quoteJson(h.name) + ",\"count\":" + std::to_string(h.count) + "}";
        });

        if (report.hasHarp) {
            const auto& dictionary = getHarpDictionary();
            out << ",\"harpDictionary\":{\"regions\":{\"99999\":[\"NONE\",\"not in any region\"]";
            for (const auto& r : dictionary.regions) out << ",\"" << int64_t(r.region) << "\":[" << quoteJson(r.name) << "," << quoteJson(r.description) << "]";
            out << "},\"rules\":" << join(dictionary.rules, "{}", [](const auto& r) {return "\"" + std::to_string(r.no) + "\":" + quoteJson(r.description);}) << "}";
        }

        out << ",\"surfaces\":" << join(report.surfaces, "{}", [](const auto& s) {
            auto side = [](const Report::SurfaceMap::Side& v) {
                return "{\"area\":" + number(v.area) + ",\"reached\":" + number(v.reached) + ",\"crossings\":" + std::to_string(int64_t(v.crossings)) + ",\"density\":" + number(v.density) + ",\"angle\":" + number(v.angle) + "}";
            };
            return quoteJson(s.first) + ":{\"triangles\":" + std::to_string(s.second.faceCount) + ",\"left\":" + side(s.second.left) + ",\"right\":" + side(s.second.right) + "}";
        });

        out << "}";
        return out.str();
    }

    template<typename T>
    std::string pack(const std::vector<T>& data) {return "\"" + compress2Base64(data.data(), data.size()*sizeof(T)) + "\"";}

    // Points are written as 16-bit integers, using the bounding box of all of them
    struct PointPacker {

        Point3D origin{FLT_MAX, FLT_MAX, FLT_MAX};
        float   extent{0};

        PointPacker(const std::vector<const std::vector<Point3D>*>& lists)
        {
            Point3D last{-FLT_MAX, -FLT_MAX, -FLT_MAX};
            for (const auto* list : lists)
                for (const auto& p : *list)
                    for (int m = 0; m < 3; m++) {
                        origin[m] = std::min(origin[m], p[m]);
                        last[m]   = std::max(last[m],   p[m]);
                    }
            for (int m = 0; m < 3; m++) extent = std::max(extent, last[m] - origin[m]);
            if (extent <= 0) extent = 1;
        }

        void add(std::vector<uint16_t>& out, const std::vector<Point3D>& points) const
        {
            for (const auto& p : points)
                for (int m = 0; m < 3; m++) out.push_back(uint16_t(std::lround((p[m] - origin[m]) / extent * 65535)));
        }

        std::string packPoints(const std::vector<Point3D>& points) const
        {
            std::vector<uint16_t> out;
            add(out, points);
            return pack(out);
        }
    };

    std::string packFaces(const std::vector<std::array<int,3>>& faces)
    {
        std::vector<uint32_t> out;
        for (const auto& f : faces) out.insert(out.end(), f.begin(), f.end());
        return pack(out);
    }

    // Value that is larger than the given fraction of the others
    float findTop(std::vector<float> values, double fraction)
    {
        values.erase(std::remove_if(values.begin(), values.end(), [](float v) {return !(v > 0);}), values.end());
        if (values.empty()) return 1;
        const std::size_t n = std::size_t(fraction * double(values.size() - 1));
        std::nth_element(values.begin(), values.begin() + n, values.end());
        return values[n];
    }

    std::string writeImages(Report& report, float voxDim)
    {
        auto& count = report.streamlineCount;
        const float top = findTop(std::vector<float>(count.data, count.data + count.numel), 0.995);

        std::vector<uint8_t> density(count.numel, 0), color(3*count.numel, 0);
        int64_t n = 0;
        for (int64_t k = 0; k < count.imgDims[2]; k++)
            for (int64_t j = 0; j < count.imgDims[1]; j++)
                for (int64_t i = 0; i < count.imgDims[0]; i++, n++) {
                    const float gray = std::min(255.0f, 255 * std::log1p(float(*count.at(i,j,k))) / std::log1p(top));
                    float d[3], len = 0;
                    for (int m = 0; m < 3; m++) {
                        d[m] = *report.direction.at(i,j,k,m);
                        len += d[m]*d[m];
                    }
                    density[n] = uint8_t(gray);
                    if (len > 0) for (int m = 0; m < 3; m++) color[3*n + m] = uint8_t(d[m] / std::sqrt(len) * gray);
                }

        float ijk[3] = {0,0,0}, origin[3];
        count.to_xyz(ijk, origin);

        std::ostringstream out;
        out << "{\"dims\":[" << count.imgDims[0] << "," << count.imgDims[1] << "," << count.imgDims[2] << "],\"voxel\":" << number(voxDim)
            << ",\"origin\":[" << number(origin[0]) << "," << number(origin[1]) << "," << number(origin[2]) << "],\"top\":" << number(top)
            << ",\"density\":" << pack(density) << ",\"direction\":" << pack(color) << "}";
        return out.str();
    }

    std::string writeMap(const std::string& name, const Report::SurfaceMap& map, const Report::Options& options)
    {
        const std::string file = (name == "cortex") ? options.cortex : options.subcortex;
        const PointPacker packer({&map.mesh.vertices, &map.unfolded});

        std::vector<uint8_t> angle;                                             // In half degrees
        for (std::size_t n = 0; n < map.angle.size(); n++) angle.push_back((map.density[n] > 0) ? uint8_t(std::max(1L, std::lround(2*map.angle[n]))) : 0);

        std::vector<uint32_t> density(map.density.size());                      // Less precise floats, which can be compressed better
        if (!density.empty()) std::memcpy(density.data(), map.density.data(), density.size()*sizeof(float));
        for (auto& d : density) d &= 0xffffe000u;

        std::ostringstream out;
        out << quoteJson(name) << ":{\"file\":" << quoteJson(getName((file != "") ? file : options.harp)) << ",\"left\":" << map.leftFaceCount << ",\"top\":" << number(findTop(map.density, 0.99))
            << ",\"vertices\":" << packer.packPoints(map.mesh.vertices) << ",\"faces\":" << packFaces(map.mesh.faces) << ",\"density\":" << pack(density) << ",\"angle\":" << pack(angle);
        if (!map.unfolded.empty()) out << ",\"unfolded\":" << packer.packPoints(map.unfolded);
        out << "}";
        return out.str();
    }

    std::string writeData(Report& report, const Report::Options& options, const std::string& metrics, const std::string& details)
    {
        std::vector<const std::vector<Point3D>*> lists = {&report.outline.vertices};
        for (const auto& s : report.streamlines) lists.push_back(&s);
        const PointPacker packer(lists);

        std::vector<uint16_t> points;
        for (const auto& s : report.streamlines) packer.add(points, s);

        std::ostringstream out;
        out << "{\"metrics\":" << metrics << ",\"tracking\":" << quoteJson(removeFolders(details))
            << ",\"lines\":{\"points\":" << options.pointCount << ",\"ranges\":"
            << join(report.samples, "{}", [](const auto& s) {return quoteJson(s.first) + ":[" + std::to_string(s.second.begin) + "," + std::to_string(s.second.count) + "]";})
            << ",\"data\":" << pack(points) << "}"
            << ",\"surface\":{\"vertices\":" << packer.packPoints(report.outline.vertices) << ",\"faces\":" << packFaces(report.outline.faces) << "}"
            << ",\"space\":{\"origin\":[" << number(packer.origin[0]) << "," << number(packer.origin[1]) << "," << number(packer.origin[2]) << "],\"extent\":" << number(packer.extent) << "}"
            << ",\"image\":" << writeImages(report, options.voxDim)
            << ",\"maps\":" << join(report.surfaces, "{}", [&](const auto& s) {return writeMap(s.first, s.second, options);})
            << "}";
        return out.str();
    }

    bool writeText(const std::string& fname, const std::string& text)
    {
        std::ofstream out(fname, std::ios::binary);
        out << text;
        out.close();
        if (!out) disp(MSG_ERROR, "Failed to write %s", fname.c_str());
        return bool(out);
    }

}

bool writeReport(const std::string& tractogram, const std::string& out, const TractogramReport::Options& options, const std::string& details, const std::string& out_metrics)
{
    Report report;
    if (!report.run(tractogram, options)) {
        disp(MSG_ERROR,"Failed to prepare the report.");
        return false;
    }

    const std::string metrics = writeMetrics(report, tractogram, options);
    const std::string marker  = "@@REPORT_DATA@@";
    std::string page(reinterpret_cast<const char*>(REPORT_PAGE));
    page.replace(page.find(marker), marker.size(), writeData(report, options, metrics, details));

    if (!writeText(out, page)) return false;
    if ((out_metrics != "") && !writeText(out_metrics, metrics + "\n")) return false;

    disp(MSG_INFO,"Report: %s", out.c_str());
    return true;
}
