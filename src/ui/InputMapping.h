#pragma once

#include <QImage>
#include <QPointF>
#include <QSize>
#include <QPoint>
#include <QtGlobal>
#include <cmath>
#include <optional>
#include <vector>
#include <unordered_map>

/**
 * Coordinate-encoded axis lookup tables for exact QtFast nearest-neighbor mapping.
 *
 * Build a per-axis map by encoding source index i as RGB32 pixel 0xff000000|i,
 * scaling with Qt::IgnoreAspectRatio + Qt::FastTransformation, then decoding
 * each destination pixel's low-24 bits into map[p].
 *
 * Cache key: (sourceExtent, physicalExtent) per axis. Only 2 small vectors.
 * Do NOT divide by nominalScale — DPR is explicit.
 */
namespace InputMapping {

inline std::vector<int> nearestAxis(int sourceExtent, int physicalExtent) {
    if (sourceExtent <= 0 || sourceExtent > 0x1000000 || physicalExtent <= 0)
        return {};
    QImage encoded(sourceExtent, 1, QImage::Format_RGB32);
    if (encoded.isNull()) return {};
    encoded.setDevicePixelRatio(1);
    for (int i = 0; i < sourceExtent; ++i)
        encoded.setPixel(i, 0, 0xff000000u | quint32(i));
    const QImage sampled = encoded.scaled(physicalExtent, 1,
        Qt::IgnoreAspectRatio, Qt::FastTransformation);
    if (sampled.isNull()) return {};
    std::vector<int> map(physicalExtent);
    for (int p = 0; p < physicalExtent; ++p)
        map[p] = int(sampled.pixel(p, 0) & 0x00ffffffu);
    return map;
}

/**
 * Map a widget-local QPointF to source canonical coordinates.
 *
 * Rejects: negative, outside [0, widgetSize), nonfinite pos/DPR,
 *          device pixel indices outside presentation bounds.
 * Uses floor(pos * DPR) to find containing device pixel, then LUT lookup.
 * Do NOT divide by app scale or qRound the event position.
 */
inline std::optional<QPoint> sourcePixelAt(QPointF local, QSize widgetSize,
        qreal dpr, const std::vector<int>& xMap, const std::vector<int>& yMap) {
    if (!std::isfinite(local.x()) || !std::isfinite(local.y()) ||
        !std::isfinite(dpr) || dpr <= 0 ||
        local.x() < 0 || local.y() < 0 ||
        local.x() >= widgetSize.width() || local.y() >= widgetSize.height())
        return std::nullopt;
    // Bounds-before-cast: reject if scaled coordinates would exceed map sizes.
    // Prevents overflow/underflow from extreme finite inputs.
    const double scaledX = local.x() * dpr;
    const double scaledY = local.y() * dpr;
    if (scaledX < 0 || scaledY < 0 ||
        scaledX > static_cast<double>(xMap.size()) ||
        scaledY > static_cast<double>(yMap.size()))
        return std::nullopt;
    const int px = static_cast<int>(std::floor(scaledX));
    const int py = static_cast<int>(std::floor(scaledY));
    if (px < 0 || py < 0 || px >= static_cast<int>(xMap.size()) ||
        py >= static_cast<int>(yMap.size()))
        return std::nullopt;
    return QPoint(xMap[static_cast<size_t>(px)], yMap[static_cast<size_t>(py)]);
}

/**
 * Forward mapping: given a source canonical coordinate (col, row),
 * find the first destination device pixel whose sampled source >=
 * the canonical boundary (floor of col*scale).
 *
 * Used for popup anchor positioning: the first destination pixel that
 * maps back to the same canonical cell ensures consistent hit-test
 * and popup placement.
 */
inline QPoint forwardAnchor([[maybe_unused]] int srcCol, [[maybe_unused]] int srcRow,
        [[maybe_unused]] int sourceW, [[maybe_unused]] int sourceH,
        int physicalW, int physicalH,
        const std::vector<int>& xMap, const std::vector<int>& yMap) {
    // Guard against mismatched caller dimensions — validate map sizes.
    if (xMap.empty() || yMap.empty() ||
        physicalW <= 0 || physicalH <= 0 ||
        static_cast<size_t>(physicalW) > xMap.size() ||
        static_cast<size_t>(physicalH) > yMap.size())
        return QPoint(0, 0);
    // The canonical boundary for source col is floor(srcCol * 1) = srcCol.
    // Find first dest pixel px where xMap[px] >= srcCol.
    int destX = 0;
    for (int px = 0; px < physicalW && px < static_cast<int>(xMap.size()); ++px) {
        if (xMap[static_cast<size_t>(px)] >= srcCol) { destX = px; break; }
    }
    int destY = 0;
    for (int py = 0; py < physicalH && py < static_cast<int>(yMap.size()); ++py) {
        if (yMap[static_cast<size_t>(py)] >= srcRow) { destY = py; break; }
    }
    return QPoint(destX, destY);
}

} // namespace InputMapping
