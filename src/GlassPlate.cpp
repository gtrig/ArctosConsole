#include "GlassPlate.h"

#include <QPainter>
#include <QQuickWindow>

#include <algorithm>
#include <cmath>

namespace {

inline float clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

inline float hash21(int x, int y, int seed)
{
    quint32 n = quint32(x) * 374761393u + quint32(y) * 668265263u + quint32(seed) * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    n ^= n >> 16;
    return float(n & 0x00ffffffu) / 16777215.0f;
}

inline float fade(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

inline float smoothstep(float e0, float e1, float x)
{
    const float t = clampf((x - e0) / std::max(1.0e-5f, e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float valueNoise(float x, float y, int seed)
{
    const int x0 = int(std::floor(x));
    const int y0 = int(std::floor(y));
    const float fx = fade(x - float(x0));
    const float fy = fade(y - float(y0));
    const float n00 = hash21(x0, y0, seed);
    const float n10 = hash21(x0 + 1, y0, seed);
    const float n01 = hash21(x0, y0 + 1, seed);
    const float n11 = hash21(x0 + 1, y0 + 1, seed);
    const float nx0 = n00 + (n10 - n00) * fx;
    const float nx1 = n01 + (n11 - n01) * fx;
    return nx0 + (nx1 - nx0) * fy;
}

float fbm(float x, float y, int octaves, int seed)
{
    float v = 0.0f;
    float a = 0.5f;
    float f = 1.0f;
    float nrm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        v += a * valueNoise(x * f, y * f, seed + i * 19);
        nrm += a;
        a *= 0.5f;
        f *= 2.03f;
    }
    return v / nrm;
}

struct WorleyHit {
    float f1 = 1.0e9f;
    float cellX = 0.0f;
    float cellY = 0.0f;
    float offX = 0.0f;
    float offY = 0.0f;
};

WorleyHit worley(float x, float y, int seed)
{
    const int x0 = int(std::floor(x));
    const int y0 = int(std::floor(y));
    const float fx = x - float(x0);
    const float fy = y - float(y0);
    WorleyHit hit;
    for (int oy = -1; oy <= 1; ++oy) {
        for (int ox = -1; ox <= 1; ++ox) {
            const int cx = x0 + ox;
            const int cy = y0 + oy;
            const float jx = hash21(cx, cy, seed);
            const float jy = hash21(cx, cy, seed + 41);
            const float dx = float(ox) + jx - fx;
            const float dy = float(oy) + jy - fy;
            const float d = dx * dx + dy * dy;
            if (d < hit.f1) {
                hit.f1 = d;
                hit.cellX = float(cx);
                hit.cellY = float(cy);
                hit.offX = dx;
                hit.offY = dy;
            }
        }
    }
    hit.f1 = std::sqrt(hit.f1);
    return hit;
}

void boxBlur(QVector<float> &field, int width, int height, int radius)
{
    if (radius <= 0 || width <= 0 || height <= 0)
        return;
    QVector<float> tmp(field.size());
    const int span = radius * 2 + 1;
    for (int y = 0; y < height; ++y) {
        float sum = 0.0f;
        for (int x = -radius; x <= radius; ++x)
            sum += field[y * width + std::clamp(x, 0, width - 1)];
        for (int x = 0; x < width; ++x) {
            tmp[y * width + x] = sum / float(span);
            const int leave = std::clamp(x - radius, 0, width - 1);
            const int enter = std::clamp(x + radius + 1, 0, width - 1);
            sum += field[y * width + enter] - field[y * width + leave];
        }
    }
    for (int x = 0; x < width; ++x) {
        float sum = 0.0f;
        for (int y = -radius; y <= radius; ++y)
            sum += tmp[std::clamp(y, 0, height - 1) * width + x];
        for (int y = 0; y < height; ++y) {
            field[y * width + x] = sum / float(span);
            const int leave = std::clamp(y - radius, 0, height - 1);
            const int enter = std::clamp(y + radius + 1, 0, height - 1);
            sum += tmp[enter * width + x] - tmp[leave * width + x];
        }
    }
}

inline void sampleBilinear(const QImage &img, float x, float y, float *rgb)
{
    const int w = img.width();
    const int h = img.height();
    x = clampf(x, 0.0f, float(w) - 1.001f);
    y = clampf(y, 0.0f, float(h) - 1.001f);
    const int x0 = int(x);
    const int y0 = int(y);
    const int x1 = std::min(x0 + 1, w - 1);
    const int y1 = std::min(y0 + 1, h - 1);
    const float fx = x - float(x0);
    const float fy = y - float(y0);
    const QRgb c00 = img.pixel(x0, y0);
    const QRgb c10 = img.pixel(x1, y0);
    const QRgb c01 = img.pixel(x0, y1);
    const QRgb c11 = img.pixel(x1, y1);
    const float r0 = qRed(c00) + (qRed(c10) - qRed(c00)) * fx;
    const float r1 = qRed(c01) + (qRed(c11) - qRed(c01)) * fx;
    const float g0 = qGreen(c00) + (qGreen(c10) - qGreen(c00)) * fx;
    const float g1 = qGreen(c01) + (qGreen(c11) - qGreen(c01)) * fx;
    const float b0 = qBlue(c00) + (qBlue(c10) - qBlue(c00)) * fx;
    const float b1 = qBlue(c01) + (qBlue(c11) - qBlue(c01)) * fx;
    rgb[0] = r0 + (r1 - r0) * fy;
    rgb[1] = g0 + (g1 - g0) * fy;
    rgb[2] = b0 + (b1 - b0) * fy;
}

void normalizeField(QVector<float> &field)
{
    float minH = 1.0e9f;
    float maxH = -1.0e9f;
    for (float h : field) {
        minH = std::min(minH, h);
        maxH = std::max(maxH, h);
    }
    const float range = std::max(1.0e-5f, maxH - minH);
    for (float &h : field)
        h = (h - minH) / range;
}

inline float softLobe(float u, float v, float cx, float cy, float ang, float sx, float sy)
{
    const float ca = std::cos(ang);
    const float sa = std::sin(ang);
    const float x = (u - cx) * ca - (v - cy) * sa;
    const float y = (u - cx) * sa + (v - cy) * ca;
    return std::exp(-(x * x) / (sx * sx) - (y * y) / (sy * sy));
}

// Soft reflected light on a polished pane. No pictured frame or mullions:
// a broad halo, a brighter core, and a faint second catch.
float glassReflection(float u, float v)
{
    const float sky = 0.06f * std::pow(clampf(1.08f - v, 0.0f, 1.0f), 1.25f);
    const float halo = 0.34f * softLobe(u, v, 0.30f, 0.40f, -0.58f, 0.40f, 0.17f);
    const float body = 0.62f * softLobe(u, v, 0.27f, 0.37f, -0.58f, 0.26f, 0.10f);
    const float core = 0.70f * softLobe(u, v, 0.23f, 0.33f, -0.58f, 0.11f, 0.042f);
    const float side = 0.18f * softLobe(u, v, 0.74f, 0.24f, 0.18f, 0.08f, 0.038f);
    return sky + halo + body + core + side;
}

} // namespace

GlassPlate::GlassPlate(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setOpaquePainting(true);
    setAntialiasing(false);
    setFillColor(Qt::transparent);
}

bool GlassPlate::needsHeight() const
{
    return m_kind != QLatin1String("scanlines");
}

void GlassPlate::setKind(const QString &kind)
{
    QString next = QStringLiteral("frosted");
    if (kind == QLatin1String("clear") || kind == QLatin1String("refraction")
        || kind == QLatin1String("ripple") || kind == QLatin1String("scanlines"))
        next = kind;
    if (m_kind == next)
        return;
    m_kind = next;
    invalidateHeight();
    emit plateChanged();
    update();
}

void GlassPlate::setFillColor(const QColor &color)
{
    if (m_fillColor == color)
        return;
    m_fillColor = color;
    invalidatePlate();
    emit plateChanged();
}

void GlassPlate::setImagePath(const QString &path)
{
    if (m_imagePath == path)
        return;
    m_imagePath = path;
    invalidatePlate();
    emit plateChanged();
}

void GlassPlate::setImageMode(bool enabled)
{
    if (m_imageMode == enabled)
        return;
    m_imageMode = enabled;
    invalidatePlate();
    emit plateChanged();
}

void GlassPlate::setStrength(qreal strength)
{
    const qreal next = qBound(0.0, strength, 1.0);
    if (qFuzzyCompare(m_strength + 1.0, next + 1.0))
        return;
    m_strength = next;
    invalidatePlate();
    emit plateChanged();
}

void GlassPlate::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        invalidateHeight();
        update();
    }
}

void GlassPlate::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickPaintedItem::itemChange(change, value);
    if (change == ItemDevicePixelRatioHasChanged || change == ItemSceneChange) {
        invalidateHeight();
        update();
    }
}

void GlassPlate::invalidateHeight()
{
    m_height.clear();
    m_heightW = 0;
    m_heightH = 0;
    m_heightKind.clear();
    m_dirty = true;
}

void GlassPlate::invalidatePlate()
{
    m_dirty = true;
    update();
}

void GlassPlate::paint(QPainter *painter)
{
    rebuildIfNeeded();
    if (m_cache.isNull())
        return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawImage(boundingRect(), m_cache);
}

void GlassPlate::rebuildIfNeeded()
{
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const int pw = std::max(1, int(std::ceil(width() * dpr)));
    const int ph = std::max(1, int(std::ceil(height() * dpr)));
    if (!m_dirty && m_cache.width() == pw && m_cache.height() == ph)
        return;
    ensureHeight(pw, ph, dpr);
    m_cache = buildPlate(pw, ph, dpr);
    m_dirty = false;
}

void GlassPlate::ensureHeight(int width, int height, qreal dpr)
{
    const bool heightReady = needsHeight() ? m_height.size() == width * height : m_height.isEmpty();
    if (m_heightW == width && m_heightH == height && m_heightKind == m_kind
        && qFuzzyCompare(m_heightDpr + 1.0, dpr + 1.0) && heightReady)
        return;

    m_heightW = width;
    m_heightH = height;
    m_heightDpr = dpr;
    m_heightKind = m_kind;

    const float scale = float(dpr);

    if (!needsHeight()) {
        m_height.clear();
        return;
    }

    m_height.resize(width * height);

    if (m_kind == QLatin1String("refraction")) {
        for (int y = 0; y < height; ++y) {
            const float py = float(y) / scale;
            for (int x = 0; x < width; ++x) {
                const float px = float(x) / scale;
                const float wave = 0.46f * std::sin(px / 150.0f + py / 210.0f + 0.4f)
                    + 0.32f * std::sin(px / 92.0f - py / 130.0f + 1.7f)
                    + 0.22f * std::sin(px / 64.0f + py / 78.0f - 0.6f)
                    + 0.12f * std::sin(px / 210.0f - py / 48.0f);
                m_height[y * width + x] = 0.50f + 0.22f * wave;
            }
        }
        const int blurRadius = std::max(1, int(std::round(1.1f * dpr)));
        boxBlur(m_height, width, height, blurRadius);
        return;
    }

    if (m_kind == QLatin1String("ripple")) {
        const float cx = 0.50f * float(width);
        const float cy = 0.48f * float(height);
        const float waveLen = 78.0f * scale;
        const float fallR = 520.0f * scale;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const float dx = float(x) - cx;
                const float dy = float(y) - cy;
                const float r = std::sqrt(dx * dx + dy * dy) + 1.0e-3f;
                const float fall = std::exp(-r / fallR);
                const float phase = r / waveLen * 6.2831853f;
                m_height[y * width + x] = fall * std::sin(phase);
            }
        }
        const int blurRadius = std::max(2, int(std::round(2.0f * dpr)));
        boxBlur(m_height, width, height, blurRadius);
        return;
    }

    if (clearKind()) {
        for (int y = 0; y < height; ++y) {
            const float py = float(y) / scale;
            for (int x = 0; x < width; ++x) {
                const float px = float(x) / scale;
                const float wave = 0.55f * std::sin(px / 220.0f + py / 360.0f + 0.4f)
                    + 0.45f * std::sin(px / 100.0f - py / 160.0f + 1.5f)
                    + 0.18f * std::sin(px / 58.0f + py / 80.0f);
                // Keep the pane itself gently waved. The polished edge is shaded
                // separately so the lip does not flatten these waves.
                m_height[y * width + x] = 0.50f + 0.16f * wave;
            }
        }
        const int blurRadius = std::max(1, int(std::round(1.2f * dpr)));
        boxBlur(m_height, width, height, blurRadius);
        return;
    }

    for (int y = 0; y < height; ++y) {
        const float py = float(y) / scale;
        for (int x = 0; x < width; ++x) {
            const float px = float(x) / scale;
            const float warpX = px + 24.0f * fbm(px / 78.0f, py / 78.0f, 4, 2);
            const float warpY = py + 24.0f * fbm(px / 78.0f, py / 78.0f, 4, 6);

            const WorleyHit a = worley(warpX / 13.5f, warpY / 13.5f, 5);
            const WorleyHit b = worley(warpX / 7.4f, warpY / 7.4f, 19);

            float capA = clampf(1.0f - a.f1 * 1.05f, 0.0f, 1.0f);
            capA = capA * capA * (3.0f - 2.0f * capA);
            float capB = clampf(1.0f - b.f1 * 1.15f, 0.0f, 1.0f);
            capB = capB * capB * (3.0f - 2.0f * capB);

            const int cx = int(a.cellX);
            const int cy = int(a.cellY);
            const float tilt = (hash21(cx, cy, 21) * 2.0f - 1.0f) * a.offX
                + (hash21(cx, cy, 29) * 2.0f - 1.0f) * a.offY;
            float h = 0.50f * capA + 0.24f * capB + 0.16f * hash21(cx, cy, 7) + 0.28f * tilt;
            h += 0.08f * fbm(px / 22.0f, py / 22.0f, 3, 4);
            m_height[y * width + x] = h;
        }
    }

    normalizeField(m_height);
    const int blurRadius = std::max(1, int(std::round(dpr)));
    boxBlur(m_height, width, height, blurRadius);
}

QImage GlassPlate::loadCoverImage(int width, int height) const
{
    QString path = m_imagePath;
    if (path.startsWith(QLatin1String("file://")))
        path = path.mid(7);
    QImage src(path);
    if (src.isNull())
        return {};
    src = src.convertToFormat(QImage::Format_RGB32);
    const qreal scale = std::max(qreal(width) / src.width(), qreal(height) / src.height());
    const int dw = std::max(1, int(std::ceil(src.width() * scale)));
    const int dh = std::max(1, int(std::ceil(src.height() * scale)));
    const QImage scaled = src.scaled(dw, dh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const int ox = std::max(0, (dw - width) / 2);
    const int oy = std::max(0, (dh - height) / 2);
    return scaled.copy(ox, oy, width, height);
}

QImage GlassPlate::buildPlate(int width, int height, qreal dpr) const
{
    QImage plate(width, height, QImage::Format_RGB32);
    if (m_imageMode) {
        const QImage covered = loadCoverImage(width, height);
        if (!covered.isNull())
            plate = covered;
        else
            plate.fill(m_fillColor.rgb());
    } else {
        plate.fill(m_fillColor.rgb());
    }

    if (m_strength <= 0.001)
        return plate;
    if (m_kind == QLatin1String("scanlines"))
        return buildScanlines(plate, width, height, dpr);
    if (m_height.size() != width * height)
        return plate;
    if (m_kind == QLatin1String("refraction"))
        return buildRefraction(plate, width, height, dpr);
    if (m_kind == QLatin1String("ripple"))
        return buildRipple(plate, width, height, dpr);
    return clearKind() ? buildClear(plate, width, height, dpr)
                       : buildFrosted(plate, width, height, dpr);
}

QImage GlassPlate::buildFrosted(const QImage &plate, int width, int height, qreal dpr) const
{
    const float s = float(m_strength);
    QImage out(width, height, QImage::Format_RGB32);
    const float bump = (18.0f + 34.0f * s) * float(dpr);
    const float refr = (10.0f + 34.0f * s) * float(dpr);
    const float scatter = (1.8f + 2.8f * s) * float(dpr);

    const float lx = -0.40f;
    const float ly = -0.55f;
    const float lz = 0.73f;
    const float llen = std::sqrt(lx * lx + ly * ly + lz * lz);
    const float Lx = lx / llen;
    const float Ly = ly / llen;
    const float Lz = lz / llen;
    float Hx = Lx;
    float Hy = Ly;
    float Hz = Lz + 1.0f;
    const float hlen = std::sqrt(Hx * Hx + Hy * Hy + Hz * Hz);
    Hx /= hlen;
    Hy /= hlen;
    Hz /= hlen;
    const float specPower = 28.0f - 8.0f * s;

    auto heightAt = [&](int x, int y) {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return m_height[y * width + x];
    };

    for (int y = 0; y < height; ++y) {
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const float dx = (heightAt(x + 1, y) - heightAt(x - 1, y)) * 0.5f;
            const float dy = (heightAt(x, y + 1) - heightAt(x, y - 1)) * 0.5f;
            float nx = -dx * bump;
            float ny = -dy * bump;
            float nz = 1.0f;
            const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
            nx *= inv;
            ny *= inv;
            nz *= inv;

            const float sx = float(x) + nx * refr;
            const float sy = float(y) + ny * refr;
            float col[3];
            sampleBilinear(plate, sx, sy, col);

            float tap[3];
            sampleBilinear(plate, sx + scatter, sy + scatter * 0.35f, tap);
            col[0] += tap[0];
            col[1] += tap[1];
            col[2] += tap[2];
            sampleBilinear(plate, sx - scatter * 0.55f, sy + scatter, tap);
            col[0] += tap[0];
            col[1] += tap[1];
            col[2] += tap[2];
            sampleBilinear(plate, sx + scatter * 0.25f, sy - scatter, tap);
            col[0] += tap[0];
            col[1] += tap[1];
            col[2] += tap[2];
            col[0] *= 0.25f;
            col[1] *= 0.25f;
            col[2] *= 0.25f;

            const float ndotl = clampf(nx * Lx + ny * Ly + nz * Lz, 0.0f, 1.0f);
            const float ndoth = clampf(nx * Hx + ny * Hy + nz * Hz, 0.0f, 1.0f);
            const float spec = std::pow(ndoth, specPower);
            const float shade = 0.42f + 0.70f * ndotl;
            const float mixShade = (1.0f - 0.72f * s) + 0.72f * s * shade;
            const float surface = (8.0f + 36.0f * ndotl) * s;
            const float specAdd = spec * (55.0f + 120.0f * s);

            float r = col[0] * mixShade + surface * 0.90f + specAdd;
            float g = col[1] * mixShade + surface * 0.94f + specAdd;
            float b = col[2] * mixShade + surface * 1.00f + specAdd;
            r = r * (1.0f - 0.03f * s) + 214.0f * 0.03f * s;
            g = g * (1.0f - 0.03f * s) + 218.0f * 0.03f * s;
            b = b * (1.0f - 0.03f * s) + 226.0f * 0.03f * s;

            dst[x] = qRgb(int(clampf(r, 0.0f, 255.0f) + 0.5f),
                          int(clampf(g, 0.0f, 255.0f) + 0.5f),
                          int(clampf(b, 0.0f, 255.0f) + 0.5f));
        }
    }
    return out;
}

QImage GlassPlate::buildClear(const QImage &plate, int width, int height, qreal dpr) const
{
    const float s = float(m_strength);
    QImage out(width, height, QImage::Format_RGB32);
    const float bump = (128.0f + 36.0f * s) * float(dpr);
    const float refr = (m_imageMode ? (11.0f + 13.0f * s) : (2.0f + 3.0f * s)) * float(dpr);
    const float warp = 0.020f + 0.012f * s;

    const float lx = -0.40f;
    const float ly = -0.56f;
    const float lz = 0.72f;
    const float llen = std::sqrt(lx * lx + ly * ly + lz * lz);
    const float Lx = lx / llen;
    const float Ly = ly / llen;
    const float Lz = lz / llen;
    float Hx = Lx;
    float Hy = Ly;
    float Hz = Lz + 1.0f;
    const float hlen = std::sqrt(Hx * Hx + Hy * Hy + Hz * Hz);
    Hx /= hlen;
    Hy /= hlen;
    Hz /= hlen;
    const float specPower = 56.0f - 12.0f * s;

    auto heightAt = [&](int x, int y) {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return m_height[y * width + x];
    };

    const float scale = float(dpr);
    for (int y = 0; y < height; ++y) {
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        const float v = height > 1 ? float(y) / float(height - 1) : 0.0f;
        for (int x = 0; x < width; ++x) {
            const float u = width > 1 ? float(x) / float(width - 1) : 0.0f;
            const float dx = (heightAt(x + 1, y) - heightAt(x - 1, y)) * 0.5f;
            const float dy = (heightAt(x, y + 1) - heightAt(x, y - 1)) * 0.5f;
            float nx = -dx * bump;
            float ny = -dy * bump;
            float nz = 1.0f;
            const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
            nx *= inv;
            ny *= inv;
            nz *= inv;

            float col[3];
            sampleBilinear(plate, float(x) + nx * refr, float(y) + ny * refr, col);

            const float eu = clampf(u + nx * warp, -0.08f, 1.08f);
            const float ev = clampf(v + ny * warp, -0.08f, 1.08f);
            const float env = glassReflection(eu, ev);
            const float ghost = 0.22f * softLobe(eu + 0.016f, ev + 0.012f, 0.27f, 0.37f, -0.58f, 0.28f, 0.11f)
                + 0.16f * softLobe(eu + 0.016f, ev + 0.012f, 0.23f, 0.33f, -0.58f, 0.12f, 0.046f);
            const float refl = env + ghost;
            const float fres = 0.04f + 0.96f * std::pow(1.0f - clampf(nz, 0.0f, 1.0f), 1.8f);

            const float ndotl = clampf(nx * Lx + ny * Ly + nz * Lz, 0.0f, 1.0f);
            const float ndoth = clampf(nx * Hx + ny * Hy + nz * Hz, 0.0f, 1.0f);
            const float spec = std::pow(ndoth, specPower);
            const float edge = float(std::min(std::min(x, width - 1 - x), std::min(y, height - 1 - y)));
            const float rim = std::exp(-((edge - 1.1f * scale) * (edge - 1.1f * scale))
                                       / (2.0f * (0.7f * scale) * (0.7f * scale)));
            const float bevel = (1.0f - smoothstep(1.0f * scale, 8.5f * scale, edge))
                * smoothstep(0.25f * scale, 1.6f * scale, edge);
            const float catchLight = bevel * (0.28f + 0.72f * ndotl);
            const float groove = std::exp(-((edge - 7.0f * scale) * (edge - 7.0f * scale))
                                          / (2.0f * (1.7f * scale) * (1.7f * scale)));

            const float reflGain = m_imageMode ? (28.0f + 22.0f * s)
                                               : (86.0f + 48.0f * s) * (0.68f + 0.32f * s);
            const float specGain = m_imageMode ? (8.0f + 10.0f * s) : (16.0f + 20.0f * s);
            const float add = refl * (0.82f + 0.55f * fres) * reflGain
                + spec * specGain
                + catchLight * (34.0f + 20.0f * s)
                + rim * (42.0f + 22.0f * s) * (0.58f + 0.42f * ndotl);

            const float transmit = 0.990f - 0.014f * s;
            float r = col[0] * transmit + add * 0.90f;
            float g = col[1] * transmit + add * 0.94f;
            float b = col[2] * transmit + add * 1.00f;
            r -= groove * (5.5f + 3.5f * s);
            g -= groove * (5.5f + 3.5f * s);
            b -= groove * (5.5f + 3.5f * s);
            const float cool = (1.0f - smoothstep(0.0f, 5.5f * scale, edge)) * (4.0f + 4.0f * s);
            g += cool * 0.50f;
            b += cool * 0.80f;

            dst[x] = qRgb(int(clampf(r, 0.0f, 255.0f) + 0.5f),
                          int(clampf(g, 0.0f, 255.0f) + 0.5f),
                          int(clampf(b, 0.0f, 255.0f) + 0.5f));
        }
    }
    return out;
}

QImage GlassPlate::buildRefraction(const QImage &plate, int width, int height, qreal dpr) const
{
    const float s = float(m_strength);
    QImage out(width, height, QImage::Format_RGB32);
    const float bump = (90.0f + 40.0f * s) * float(dpr);
    const float refr = (m_imageMode ? (22.0f + 34.0f * s) : 0.0f) * float(dpr);

    const float lx = -0.34f;
    const float ly = -0.52f;
    const float lz = 0.78f;
    const float llen = std::sqrt(lx * lx + ly * ly + lz * lz);
    const float Lx = lx / llen;
    const float Ly = ly / llen;
    const float Lz = lz / llen;

    auto heightAt = [&](int x, int y) {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return m_height[y * width + x];
    };

    for (int y = 0; y < height; ++y) {
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const float dx = (heightAt(x + 1, y) - heightAt(x - 1, y)) * 0.5f;
            const float dy = (heightAt(x, y + 1) - heightAt(x, y - 1)) * 0.5f;
            float nx = -dx * bump;
            float ny = -dy * bump;
            float nz = 1.0f;
            const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
            nx *= inv;
            ny *= inv;
            nz *= inv;

            float col[3];
            sampleBilinear(plate, float(x) + nx * refr, float(y) + ny * refr, col);

            const float lap = heightAt(x + 1, y) + heightAt(x - 1, y)
                + heightAt(x, y + 1) + heightAt(x, y - 1) - 4.0f * heightAt(x, y);
            const float focus = clampf(-lap * (140.0f / std::max(1.0f, float(dpr))), 0.0f, 1.5f);
            const float ndotl = clampf(nx * Lx + ny * Ly + nz * Lz, 0.0f, 1.0f);
            const float h = heightAt(x, y);

            float r;
            float g;
            float b;
            if (m_imageMode) {
                const float shade = 0.95f + 0.08f * ndotl;
                r = col[0] * shade + focus * (12.0f + 18.0f * s) * 0.94f + (ndotl - 0.74f) * (12.0f + 14.0f * s);
                g = col[1] * shade + focus * (12.0f + 18.0f * s) * 0.97f + (ndotl - 0.74f) * (12.0f + 14.0f * s);
                b = col[2] * shade + focus * (12.0f + 18.0f * s) + (ndotl - 0.74f) * (12.0f + 14.0f * s);
            } else {
                const float shade = (ndotl - 0.56f) * (92.0f + 64.0f * s);
                const float vein = focus * (46.0f + 48.0f * s);
                const float thick = (h - 0.5f) * (38.0f + 26.0f * s);
                r = col[0] + shade * 0.86f + vein * 0.92f + thick * 0.55f;
                g = col[1] + shade * 0.92f + vein * 0.96f + thick * 0.76f;
                b = col[2] + shade + vein + thick;
            }

            // Break 8-bit contours on the dark fill without changing the warp.
            const float grain = hash21(x, y, 11) - 0.5f;
            dst[x] = qRgb(int(clampf(r + grain, 0.0f, 255.0f) + 0.5f),
                          int(clampf(g + grain, 0.0f, 255.0f) + 0.5f),
                          int(clampf(b + grain, 0.0f, 255.0f) + 0.5f));
        }
    }
    return out;
}

QImage GlassPlate::buildRipple(const QImage &plate, int width, int height, qreal dpr) const
{
    const float s = float(m_strength);
    QImage out(width, height, QImage::Format_RGB32);
    const float bump = (36.0f + 16.0f * s) * float(dpr);
    const float scale = float(dpr);

    const float cx = 0.50f * float(width);
    const float cy = 0.48f * float(height);
    const float waveLen = 78.0f * scale;
    const float fallR = 520.0f * scale;

    const float lx = -0.36f;
    const float ly = -0.55f;
    const float lz = 0.75f;
    const float llen = std::sqrt(lx * lx + ly * ly + lz * lz);
    const float Lx = lx / llen;
    const float Ly = ly / llen;
    const float Lz = lz / llen;
    float Hx = Lx;
    float Hy = Ly;
    float Hz = Lz + 1.0f;
    const float hlen = std::sqrt(Hx * Hx + Hy * Hy + Hz * Hz);
    Hx /= hlen;
    Hy /= hlen;
    Hz /= hlen;
    const float specPower = 14.0f - 3.0f * s;

    auto heightAt = [&](int x, int y) {
        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);
        return m_height[y * width + x];
    };

    for (int y = 0; y < height; ++y) {
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const float dx = (heightAt(x + 1, y) - heightAt(x - 1, y)) * 0.5f;
            const float dy = (heightAt(x, y + 1) - heightAt(x, y - 1)) * 0.5f;
            float nx = -dx * bump;
            float ny = -dy * bump;
            float nz = 1.0f;
            const float inv = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
            nx *= inv;
            ny *= inv;
            nz *= inv;

            const float rx = float(x) - cx;
            const float ry = float(y) - cy;
            const float r = std::sqrt(rx * rx + ry * ry) + 1.0e-3f;
            const float fall = std::exp(-r / fallR);
            const float phase = r / waveLen * 6.2831853f;
            const float disp = (8.0f + 16.0f * s) * scale * fall * std::cos(phase);
            const float sx = float(x) + (rx / r) * disp;
            const float sy = float(y) + (ry / r) * disp;

            float col[3];
            if (m_imageMode)
                sampleBilinear(plate, sx, sy, col);
            else
                sampleBilinear(plate, float(x), float(y), col);

            const float ndotl = clampf(nx * Lx + ny * Ly + nz * Lz, 0.0f, 1.0f);
            const float ndoth = clampf(nx * Hx + ny * Hy + nz * Hz, 0.0f, 1.0f);
            const float spec = std::pow(ndoth, specPower);
            const float h = heightAt(x, y);
            const float crest = std::max(h, 0.0f);
            const float trough = std::max(-h, 0.0f);

            float rr;
            float gg;
            float bb;
            if (m_imageMode) {
                const float lift = (ndotl - 0.66f) * (14.0f + 14.0f * s) + spec * (10.0f + 12.0f * s)
                    - trough * (4.0f + 5.0f * s);
                rr = col[0] + lift;
                gg = col[1] + lift;
                bb = col[2] + lift;
            } else {
                const float shade = (ndotl - 0.55f) * (26.0f + 22.0f * s);
                rr = col[0] + shade * 0.86f + crest * (5.0f + 6.0f * s) - trough * (5.0f + 5.0f * s)
                    + spec * (16.0f + 14.0f * s) * 0.93f;
                gg = col[1] + shade * 0.92f + crest * (5.0f + 6.0f * s) - trough * (5.0f + 5.0f * s)
                    + spec * (16.0f + 14.0f * s) * 0.96f;
                bb = col[2] + shade + crest * (5.0f + 6.0f * s) - trough * (5.0f + 5.0f * s)
                    + spec * (16.0f + 14.0f * s);
            }

            const float grain = hash21(x, y, 17) - 0.5f;
            dst[x] = qRgb(int(clampf(rr + grain, 0.0f, 255.0f) + 0.5f),
                          int(clampf(gg + grain, 0.0f, 255.0f) + 0.5f),
                          int(clampf(bb + grain, 0.0f, 255.0f) + 0.5f));
        }
    }
    return out;
}

QImage GlassPlate::buildScanlines(const QImage &plate, int width, int height, qreal dpr) const
{
    const float s = float(m_strength);
    QImage out(width, height, QImage::Format_RGB32);
    const float period = 3.6f * float(dpr);

    for (int y = 0; y < height; ++y) {
        const float line = 0.5f + 0.5f * std::cos((float(y) / period) * 6.2831853f);
        const float gap = std::pow(clampf(1.0f - line, 0.0f, 1.0f), 1.15f);
        const QRgb *src = reinterpret_cast<const QRgb *>(plate.constScanLine(y));
        QRgb *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const QRgb pixel = src[x];
            float r = float(qRed(pixel));
            float g = float(qGreen(pixel));
            float b = float(qBlue(pixel));
            if (m_imageMode) {
                const float dark = (0.22f + 0.36f * s) * gap;
                r *= 1.0f - dark;
                g *= 1.0f - dark;
                b *= 1.0f - dark;
            } else {
                const float dark = (0.30f + 0.32f * s) * gap;
                const float lift = (0.070f + 0.080f * s) * line * 86.0f;
                r = r * (1.0f - dark) + lift * 0.88f;
                g = g * (1.0f - dark) + lift * 0.93f;
                b = b * (1.0f - dark) + lift;
            }
            dst[x] = qRgb(int(clampf(r, 0.0f, 255.0f) + 0.5f),
                          int(clampf(g, 0.0f, 255.0f) + 0.5f),
                          int(clampf(b, 0.0f, 255.0f) + 0.5f));
        }
    }
    return out;
}
