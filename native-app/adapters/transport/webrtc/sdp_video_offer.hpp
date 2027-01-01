// SDP limits for sinks capped at 1080p (Samsung Tizen 5.5 EMSS). Ported from OpenXCloud.
#pragma once

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace xs {

// H.264 Level 4.2 bounds (RFC 6184): allow 1080p60 and reject 2560x1440.
inline constexpr const char *kH264Level42Bounds = ";max-fs=8704;max-mbps=522240";

namespace sdp_offer_detail {

inline std::string_view parse_attr_pt(std::string_view line, std::string_view prefix) {
    if (line.size() <= prefix.size() || line.substr(0, prefix.size()) != prefix) return {};
    size_t pos = prefix.size();
    const size_t start = pos;
    while (pos < line.size() && line[pos] >= '0' && line[pos] <= '9') ++pos;
    if (pos == start) return {};
    if (pos < line.size() && line[pos] != ' ' && line[pos] != '\t') return {};
    return line.substr(start, pos - start);
}

inline std::string_view parse_rtpmap_h264_pt(std::string_view line) {
    constexpr std::string_view kPrefix = "a=rtpmap:";
    const std::string_view pt = parse_attr_pt(line, kPrefix);
    if (pt.empty()) return {};
    size_t pos = kPrefix.size() + pt.size();
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) ++pos;
    const size_t codec_start = pos;
    while (pos < line.size() && line[pos] != '/' && line[pos] != ' ' && line[pos] != '\t') ++pos;
    const std::string_view codec = line.substr(codec_start, pos - codec_start);
    if (codec.size() != 4) return {};
    if (std::tolower(static_cast<unsigned char>(codec[0])) != 'h' || codec[1] != '2' ||
        codec[2] != '6' || codec[3] != '4') {
        return {};
    }
    return pt;
}

inline size_t find_pt_index(const std::vector<std::string> &pts, std::string_view pt) {
    for (size_t i = 0; i < pts.size(); ++i) {
        if (pts[i] == pt) return i;
    }
    return pts.size();
}

}  // namespace sdp_offer_detail

// Inserts or replaces RFC 6236 a=imageattr recv bounds for every H.264 payload type in the
// m=video section only (skipping RTX, non-H.264 video, and audio sections), preserving CRLF/LF.
inline std::string patch_sdp_video_imageattr(const std::string &sdp, int max_width, int max_height) {
    if (sdp.empty() || max_width <= 16 || max_height <= 16) return sdp;
    const std::string eol = sdp.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    const bool trailing_eol =
        sdp.size() >= eol.size() && sdp.compare(sdp.size() - eol.size(), eol.size(), eol) == 0;

    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos < sdp.size()) {
        const size_t nl = sdp.find('\n', pos);
        const size_t line_end = nl == std::string::npos ? sdp.size() : nl;
        std::string line = sdp.substr(pos, line_end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }

    size_t vid = lines.size();
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].rfind("m=video", 0) == 0) {
            vid = i;
            break;
        }
    }
    if (vid == lines.size()) return sdp;

    size_t end = lines.size();
    for (size_t i = vid + 1; i < lines.size(); ++i) {
        if (lines[i].rfind("m=", 0) == 0) {
            end = i;
            break;
        }
    }

    std::vector<std::string> h264_pts;
    for (size_t i = vid + 1; i < end; ++i) {
        const std::string_view pt = sdp_offer_detail::parse_rtpmap_h264_pt(lines[i]);
        if (!pt.empty() && sdp_offer_detail::find_pt_index(h264_pts, pt) == h264_pts.size()) {
            h264_pts.emplace_back(pt);
        }
    }
    if (h264_pts.empty()) return sdp;

    std::vector<bool> has_fmtp(h264_pts.size(), false);
    for (size_t i = vid + 1; i < end; ++i) {
        const std::string_view pt = sdp_offer_detail::parse_attr_pt(lines[i], "a=fmtp:");
        if (pt.empty()) continue;
        const size_t idx = sdp_offer_detail::find_pt_index(h264_pts, pt);
        if (idx < h264_pts.size()) has_fmtp[idx] = true;
    }

    const std::string bounds =
        " recv [x=[16:" + std::to_string(max_width) + "],y=[16:" + std::to_string(max_height) + "]]";
    std::vector<bool> emitted(h264_pts.size(), false);
    std::vector<std::string> rebuilt;
    rebuilt.reserve(lines.size() + h264_pts.size());

    for (size_t i = 0; i <= vid; ++i) rebuilt.push_back(lines[i]);
    for (size_t i = vid + 1; i < end; ++i) {
        const std::string_view img_pt = sdp_offer_detail::parse_attr_pt(lines[i], "a=imageattr:");
        if (!img_pt.empty() && sdp_offer_detail::find_pt_index(h264_pts, img_pt) < h264_pts.size()) {
            continue;
        }
        rebuilt.push_back(lines[i]);
        const std::string_view fmtp_pt = sdp_offer_detail::parse_attr_pt(lines[i], "a=fmtp:");
        if (!fmtp_pt.empty()) {
            const size_t idx = sdp_offer_detail::find_pt_index(h264_pts, fmtp_pt);
            if (idx < h264_pts.size() && !emitted[idx]) {
                rebuilt.push_back("a=imageattr:" + h264_pts[idx] + bounds);
                emitted[idx] = true;
            }
            continue;
        }
        const std::string_view rtp_pt = sdp_offer_detail::parse_rtpmap_h264_pt(lines[i]);
        if (!rtp_pt.empty()) {
            const size_t idx = sdp_offer_detail::find_pt_index(h264_pts, rtp_pt);
            if (idx < h264_pts.size() && !has_fmtp[idx] && !emitted[idx]) {
                rebuilt.push_back("a=imageattr:" + h264_pts[idx] + bounds);
                emitted[idx] = true;
            }
        }
    }
    for (size_t i = end; i < lines.size(); ++i) rebuilt.push_back(lines[i]);

    std::string out;
    out.reserve(sdp.size() + h264_pts.size() * (bounds.size() + 18));
    for (size_t i = 0; i < rebuilt.size(); ++i) {
        out += rebuilt[i];
        if (i + 1 < rebuilt.size() || trailing_eol) out += eol;
    }
    return out;
}

}  // namespace xs
