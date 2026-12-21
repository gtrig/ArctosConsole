import QtQuick
import QtQuick.Effects

Item {
    id: root
    property string mode: "color"
    property color fillColor: "#1a1b26"
    property string imagePath: ""
    property string effect: "none"
    property real strength: 60
    property real backgroundOpacity: 100

    readonly property real amount: Math.max(0, Math.min(1, strength / 100))
    readonly property string imageSource: {
        if (imagePath === "")
            return "";
        return imagePath.startsWith("file:") ? imagePath : "file://" + imagePath;
    }
    readonly property bool imageMode: mode === "image" && imageSource !== ""
    readonly property bool useBlur: effect === "clear"
    readonly property bool useFrosted: effect === "frosted"
    readonly property bool useWarp: effect === "ripple" || effect === "scanlines"
    readonly property bool useRefraction: effect === "refraction"
    readonly property bool useSplit: effect === "chromatic"
    readonly property bool capture: useBlur || useSplit

    opacity: backgroundOpacity / 100
    clip: true

    function requestWarpPaint() {
        if (warpCanvas.visible)
            warpCanvas.requestPaint();
    }
    function requestRefractionPaint() {
        if (refractionCanvas.visible)
            refractionCanvas.requestPaint();
    }
    function requestCloudsPaint() {
        if (cloudsCanvas.visible)
            cloudsCanvas.requestPaint();
    }
    function requestFrostedPaint() {
        if (frostedCanvas.visible)
            frostedCanvas.requestPaint();
    }

    function cssColor(color) {
        return "rgba(" + Math.round(color.r * 255) + "," + Math.round(color.g * 255) + ","
            + Math.round(color.b * 255) + "," + color.a + ")";
    }

    // Base plate: fill color plus optional wallpaper, drawn first.
    Rectangle {
        id: baseFill
        anchors.fill: parent
        color: root.fillColor
        visible: root.capture && !root.imageMode
    }
    Image {
        id: baseImage
        anchors.fill: parent
        source: root.imageSource
        fillMode: Image.PreserveAspectCrop
        visible: root.capture && root.imageMode
    }

    Item {
        id: plate
        anchors.fill: parent
        visible: !root.capture && !root.useWarp && !root.useRefraction && !root.useFrosted

        Rectangle {
            anchors.fill: parent
            color: root.fillColor
            visible: !root.imageMode
        }
        Image {
            anchors.fill: parent
            source: root.imageSource
            fillMode: Image.PreserveAspectCrop
            visible: root.imageMode
        }
    }

    Image {
        id: warpImage
        source: root.imageSource
        visible: false
        asynchronous: true
        onStatusChanged: {
            root.requestWarpPaint();
            root.requestRefractionPaint();
            root.requestFrostedPaint();
        }
    }

    // Soft light clouds for clear only (frosted gets its own diffusion
    // canvas): every blob is a radial gradient fading to zero alpha,
    // so there are no edges anywhere — pure luminance haze.
    Canvas {
        id: cloudsCanvas
        anchors.fill: parent
        visible: root.effect === "clear"
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            const peak = 0.06 + root.amount * 0.14;
            const blobs = [
                { cx: 0.18, cy: 0.12, rx: 0.30, ry: 0.20 },
                { cx: 0.62, cy: 0.05, rx: 0.34, ry: 0.16 },
                { cx: 0.90, cy: 0.30, rx: 0.24, ry: 0.26 },
                { cx: 0.30, cy: 0.55, rx: 0.32, ry: 0.24 },
                { cx: 0.78, cy: 0.72, rx: 0.28, ry: 0.30 },
                { cx: 0.12, cy: 0.85, rx: 0.26, ry: 0.18 },
            ];
            for (const b of blobs) {
                ctx.save();
                ctx.translate(b.cx * width, b.cy * height);
                ctx.scale(b.rx * width, b.ry * height);
                const g = ctx.createRadialGradient(0, 0, 0, 0, 0, 1);
                g.addColorStop(0, "rgba(255,255,255," + peak + ")");
                g.addColorStop(0.6, "rgba(255,255,255," + (peak * 0.5) + ")");
                g.addColorStop(1, "rgba(255,255,255,0)");
                ctx.fillStyle = g;
                ctx.beginPath();
                ctx.arc(0, 0, 1, 0, Math.PI * 2);
                ctx.fill();
                ctx.restore();
            }
        }
        onWidthChanged: requestCloudsPaint()
        onHeightChanged: requestCloudsPaint()
        onVisibleChanged: if (visible) requestCloudsPaint()
        Connections {
            target: root
            function onEffectChanged() { root.requestCloudsPaint(); }
            function onAmountChanged() { root.requestCloudsPaint(); }
        }
    }

    // Warp painter: base plate first, then each effect as luminance modulation
    // (screen lightens, multiply darkens) — soft gradients only, no hard edges.
    Canvas {
        id: warpCanvas
        anchors.fill: parent
        visible: root.useWarp
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            ctx.fillStyle = root.cssColor(root.fillColor);
            ctx.fillRect(0, 0, width, height);
            if (root.imageMode && warpImage.status === Image.Ready && warpImage.implicitWidth > 0) {
                const scale = Math.max(width / warpImage.implicitWidth, height / warpImage.implicitHeight);
                const dw = warpImage.implicitWidth * scale;
                const dh = warpImage.implicitHeight * scale;
                ctx.drawImage(warpImage, (width - dw) / 2, (height - dh) / 2, dw, dh);
            }

            function wavyPath(y, h, amp, freq, phase) {
                ctx.beginPath();
                const steps = 44;
                for (let i = 0; i <= steps; ++i) {
                    const t = i / steps;
                    const x = t * width;
                    const yy = y + Math.sin(t * Math.PI * 2 * freq + phase) * amp;
                    if (i === 0)
                        ctx.moveTo(x, yy);
                    else
                        ctx.lineTo(x, yy);
                }
                for (let i = steps; i >= 0; --i) {
                    const t = i / steps;
                    ctx.lineTo(t * width, y + h + Math.sin(t * Math.PI * 2 * freq + phase + 0.9) * amp);
                }
                ctx.closePath();
            }
            function wavyBand(y, h, amp, freq, phase, op, rgb, peak) {
                wavyPath(y, h, amp, freq, phase);
                const g = ctx.createLinearGradient(0, y - amp, 0, y + h + amp);
                g.addColorStop(0, "rgba(" + rgb + ",0)");
                g.addColorStop(0.5, "rgba(" + rgb + "," + peak + ")");
                g.addColorStop(1, "rgba(" + rgb + ",0)");
                ctx.globalCompositeOperation = op;
                ctx.fillStyle = g;
                ctx.fill();
                ctx.globalCompositeOperation = "source-over";
            }

            if (root.effect === "ripple") {
                // Concentric soft rings: bright ring (screen) with a dark trough (multiply) just outside it.
                const cx = width / 2;
                const cy = height / 2;
                for (let ring = 0; ring < 7; ++ring) {
                    const base = 52 + ring * 64;
                    const bright = ctx.createRadialGradient(cx, cy, Math.max(0, base - 24), cx, cy, base + 24);
                    bright.addColorStop(0, "rgba(255,255,255,0)");
                    bright.addColorStop(0.5, "rgba(255,255,255," + (0.07 + root.amount * 0.16) + ")");
                    bright.addColorStop(1, "rgba(255,255,255,0)");
                    ctx.globalCompositeOperation = "screen";
                    ctx.fillStyle = bright;
                    ctx.fillRect(0, 0, width, height);
                    const trough = ctx.createRadialGradient(cx, cy, base + 8, cx, cy, base + 40);
                    trough.addColorStop(0, "rgba(15,17,28,0)");
                    trough.addColorStop(0.5, "rgba(15,17,28," + (0.05 + root.amount * 0.12) + ")");
                    trough.addColorStop(1, "rgba(15,17,28,0)");
                    ctx.globalCompositeOperation = "multiply";
                    ctx.fillStyle = trough;
                    ctx.fillRect(0, 0, width, height);
                    ctx.globalCompositeOperation = "source-over";
                }
            } else {
                // Scanlines: fine dark row (multiply) paired with a soft bright row (screen), gently wavy.
                const period = 30;
                for (let y = 0; y < height; y += period) {
                    const amp = 7 + root.amount * 12;
                    const freq = 1.2 + (y % 60) * 0.02;
                    wavyBand(y + period * 0.5, period * 0.4, amp, freq, y * 0.08 + 0.9, "multiply", "12,14,22", 0.08 + root.amount * 0.18);
                    wavyBand(y, period * 0.4, amp, freq, y * 0.08, "screen", "255,255,255", 0.06 + root.amount * 0.14);
                }
            }
        }
        onWidthChanged: requestWarpPaint()
        onHeightChanged: requestWarpPaint()
        onVisibleChanged: if (visible) requestWarpPaint()
        Connections {
            target: root
            function onAmountChanged() { root.requestWarpPaint(); }
            function onEffectChanged() { root.requestWarpPaint(); }
            function onFillColorChanged() { root.requestWarpPaint(); }
            function onImageModeChanged() { root.requestWarpPaint(); }
        }
    }

    // Refraction: true geometric distortion of the wallpaper in 10px tiles,
    // each sampled from a sinusoidally displaced source position, plus caustics
    // at wave crests (bright) and troughs (dark) with red/cyan prismatic fringes.
    // All gradients are soft (fade to zero alpha); no hard edges.
    Canvas {
        id: refractionCanvas
        anchors.fill: parent
        visible: root.useRefraction
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);

            function waveValue(x, y) {
                return Math.sin(x * 0.02 + y * 0.013 + 0.7)
                    + Math.cos(x * 0.015 - y * 0.018 + 1.2);
            }
            function causticEllipse(cx, cy, rx, ry, rgb, peak, op) {
                ctx.save();
                ctx.translate(cx, cy);
                ctx.scale(rx, ry);
                const g = ctx.createRadialGradient(0, 0, 0, 0, 0, 1);
                g.addColorStop(0, "rgba(" + rgb + "," + peak + ")");
                g.addColorStop(0.55, "rgba(" + rgb + "," + (peak * 0.55) + ")");
                g.addColorStop(1, "rgba(" + rgb + ",0)");
                ctx.globalCompositeOperation = op;
                ctx.fillStyle = g;
                ctx.beginPath();
                ctx.arc(0, 0, 1, 0, Math.PI * 2);
                ctx.fill();
                ctx.globalCompositeOperation = "source-over";
                ctx.restore();
            }

            ctx.fillStyle = root.cssColor(root.fillColor);
            ctx.fillRect(0, 0, width, height);

            if (root.imageMode && warpImage.status === Image.Ready && warpImage.implicitWidth > 0) {
                const tile = 10;
                const amp = root.amount * 18;
                const scale = Math.max(width / warpImage.implicitWidth, height / warpImage.implicitHeight);
                const dw = warpImage.implicitWidth * scale;
                const dh = warpImage.implicitHeight * scale;
                const ox = (width - dw) / 2;
                const oy = (height - dh) / 2;
                const srcRatioX = warpImage.implicitWidth / dw;
                const srcRatioY = warpImage.implicitHeight / dh;
                for (let y = 0; y < height; y += tile) {
                    const h = Math.min(tile, height - y);
                    for (let x = 0; x < width; x += tile) {
                        const w = Math.min(tile, width - x);
                        const cx = x + w / 2;
                        const cy = y + h / 2;
                        const dx = amp * Math.sin(cx * 0.02 + cy * 0.011 + 0.5);
                        const dy = amp * Math.cos(cx * 0.013 + cy * 0.021 + 1.1);
                        const srcX = (cx + dx - ox) * srcRatioX;
                        const srcY = (cy + dy - oy) * srcRatioY;
                        const srcW = w * srcRatioX;
                        const srcH = h * srcRatioY;
                        // Clamp so the source rect stays inside the image and the
                        // destination tile is always fully filled.
                        const clampedX = Math.max(0, Math.min(srcX, Math.max(0, warpImage.implicitWidth - srcW)));
                        const clampedY = Math.max(0, Math.min(srcY, Math.max(0, warpImage.implicitHeight - srcH)));
                        ctx.drawImage(warpImage, clampedX, clampedY, srcW, srcH, x, y, w, h);
                    }
                }
            }

            // Caustics + prismatic fringes on the same wave field used for
            // displacement: crest peaks glow, troughs darken, fringes widen
            // with strength. In fill-only mode this is what shows the distortion.
            const cell = 48;
            const fringe = 3 + root.amount * 7;
            for (let cy = cell / 2; cy < height; cy += cell) {
                for (let cx = cell / 2; cx < width; cx += cell) {
                    const wave = waveValue(cx, cy);
                    if (wave > 0.8) {
                        causticEllipse(cx - fringe, cy, 16 + root.amount * 20, 9 + root.amount * 12, "255,80,140", 0.08 + root.amount * 0.12, "screen");
                        causticEllipse(cx + fringe, cy, 16 + root.amount * 20, 9 + root.amount * 12, "80,220,255", 0.08 + root.amount * 0.12, "screen");
                        causticEllipse(cx, cy, 24 + root.amount * 36, 13 + root.amount * 22, "255,240,210", 0.10 + root.amount * 0.26, "screen");
                    } else if (wave < -0.8) {
                        causticEllipse(cx, cy, 22 + root.amount * 30, 12 + root.amount * 18, "12,16,28", 0.10 + root.amount * 0.20, "multiply");
                    }
                }
            }
        }
        onWidthChanged: root.requestRefractionPaint()
        onHeightChanged: root.requestRefractionPaint()
        onVisibleChanged: if (visible) root.requestRefractionPaint()
        Connections {
            target: root
            function onAmountChanged() { root.requestRefractionPaint(); }
            function onEffectChanged() { root.requestRefractionPaint(); }
            function onFillColorChanged() { root.requestRefractionPaint(); }
            function onImageModeChanged() { root.requestRefractionPaint(); }
        }
    }

    ShaderEffectSource {
        id: plateGrab
        anchors.fill: parent
        sourceItem: plate
        hideSource: root.capture
        live: root.capture
        smooth: true
        visible: root.capture
        opacity: 0
    }

    // Clear only: soft blur of the base plate, then the haze on top.
    // Frosted gets a dedicated frostedCanvas below (true diffusion, not blur).
    MultiEffect {
        anchors.fill: parent
        source: plateGrab
        visible: root.useBlur
        blurEnabled: true
        blurMax: 48
        blur: 0.10 + root.amount * 0.30
        saturation: 1
        brightness: 0.02 * root.amount
    }

    MultiEffect {
        anchors.fill: parent
        source: plateGrab
        visible: root.useSplit
        x: -2 - root.amount * 8
        colorization: 1
        colorizationColor: "#ff3b5c"
        opacity: 0.28 + root.amount * 0.22
    }
    MultiEffect {
        anchors.fill: parent
        source: plateGrab
        visible: root.useSplit
        x: 2 + root.amount * 8
        colorization: 1
        colorizationColor: "#35e0ff"
        opacity: 0.28 + root.amount * 0.22
    }
    MultiEffect {
        anchors.fill: parent
        source: plateGrab
        visible: root.useSplit
    }

    // Frosted glass, matching a photo through rough glass: granular,
    // speckled, locally distorted. The wallpaper is drawn at half
    // resolution, then rebuilt pixel by pixel: each output pixel
    // samples the source at a position displaced by a bilinearly
    // interpolated random grid (smooth, so no tile seams) plus a
    // per-pixel jitter, averaged over a small neighbourhood for
    // diffusion. Bright/dark speckles give the sandy frost texture.
    // The result is then upscaled with smoothing. Fill-only mode
    // still shows the veil, grain and rim. Reuses warpImage; falls
    // back gracefully if the image is not Ready.
    Canvas {
        id: frostedCanvas
        anchors.fill: parent
        visible: root.useFrosted
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            ctx.imageSmoothingEnabled = true;

            function pseudo(x, y) {
                const v = Math.sin(x * 12.9898 + y * 78.233) * 43758.5453;
                return v - Math.floor(v);
            }
            function edgeBand(x, y, w, h, x0, y0, x1, y1, rgb, peak) {
                const g = ctx.createLinearGradient(x0, y0, x1, y1);
                g.addColorStop(0, "rgba(" + rgb + "," + peak + ")");
                g.addColorStop(0.55, "rgba(" + rgb + "," + (peak * 0.5) + ")");
                g.addColorStop(1, "rgba(" + rgb + ",0)");
                ctx.fillStyle = g;
                ctx.fillRect(x, y, w, h);
            }

            ctx.fillStyle = root.cssColor(root.fillColor);
            ctx.fillRect(0, 0, width, height);

            if (root.imageMode && warpImage.status === Image.Ready && warpImage.implicitWidth > 0) {
                const sw = Math.max(1, Math.floor(width / 2));
                const sh = Math.max(1, Math.floor(height / 2));
                const scale = Math.max(sw / warpImage.implicitWidth, sh / warpImage.implicitHeight);
                const dw = warpImage.implicitWidth * scale;
                const dh = warpImage.implicitHeight * scale;
                ctx.drawImage(warpImage, (sw - dw) / 2, (sh - dh) / 2, dw, dh);
                const src = ctx.getImageData(0, 0, sw, sh);
                const srcData = src.data;
                const dest = ctx.createImageData(sw, sh);
                const destData = dest.data;

                // Random displacement grid, bilinearly interpolated so
                // displacement is continuous across the whole image.
                const cell = 20;
                const gw = Math.ceil(sw / cell) + 1;
                const gh = Math.ceil(sh / cell) + 1;
                const gridX = new Array(gw * gh);
                const gridY = new Array(gw * gh);
                for (let gy = 0; gy < gh; ++gy) {
                    for (let gx = 0; gx < gw; ++gx) {
                        gridX[gy * gw + gx] = (pseudo(gx * 13.7, gy * 19.3) - 0.5) * 2;
                        gridY[gy * gw + gx] = (pseudo(gx * 17.3 + 7, gy * 13.7 + 11) - 0.5) * 2;
                    }
                }
                function samplePixel(px, py) {
                    const cx = Math.max(0, Math.min(sw - 1, Math.round(px)));
                    const cy = Math.max(0, Math.min(sh - 1, Math.round(py)));
                    const idx = (cy * sw + cx) * 4;
                    return [srcData[idx], srcData[idx + 1], srcData[idx + 2], srcData[idx + 3]];
                }

                const amp = 6 + root.amount * 8; // 6..14px at half resolution
                const jitterAmp = 2 * root.amount;
                const grainDensity = 0.25 + root.amount * 0.35;
                const grainStrength = 0.3 + root.amount * 0.4;
                const veil = 0.2 + root.amount * 0.25;

                for (let y = 0; y < sh; ++y) {
                    const fy = y / cell;
                    const iy = Math.min(Math.max(0, Math.floor(fy)), gh - 2);
                    const ty = fy - iy;
                    for (let x = 0; x < sw; ++x) {
                        const fx = x / cell;
                        const ix = Math.min(Math.max(0, Math.floor(fx)), gw - 2);
                        const tx = fx - ix;
                        // Bilinear interpolation of the displacement field.
                        const g0 = gridX[iy * gw + ix], g1 = gridX[iy * gw + ix + 1];
                        const g2 = gridX[(iy + 1) * gw + ix], g3 = gridX[(iy + 1) * gw + ix + 1];
                        const dx = (g0 * (1 - tx) * (1 - ty) + g1 * tx * (1 - ty)
                            + g2 * (1 - tx) * ty + g3 * tx * ty) * amp
                            + (pseudo(x * 19, y * 23) - 0.5) * 2 * jitterAmp;
                        const h0 = gridY[iy * gw + ix], h1 = gridY[iy * gw + ix + 1];
                        const h2 = gridY[(iy + 1) * gw + ix], h3 = gridY[(iy + 1) * gw + ix + 1];
                        const dy = (h0 * (1 - tx) * (1 - ty) + h1 * tx * (1 - ty)
                            + h2 * (1 - tx) * ty + h3 * tx * ty) * amp
                            + (pseudo(x * 23, y * 19) - 0.5) * 2 * jitterAmp;

                        // Diffusion: average the displaced sample with
                        // its right and lower neighbours (3-tap blur).
                        const p0 = samplePixel(x + dx, y + dy);
                        const p1 = samplePixel(x + dx + 1, y + dy);
                        const p2 = samplePixel(x + dx, y + dy + 1);
                        let r = (p0[0] + p1[0] + p2[0]) / 3;
                        let g = (p0[1] + p1[1] + p2[1]) / 3;
                        let b = (p0[2] + p1[2] + p2[2]) / 3;
                        let a = (p0[3] + p1[3] + p2[3]) / 3;

                        // Sandy frost speckle: bright or dark grain.
                        const gp = pseudo(x * 17, y * 19);
                        if (gp < grainDensity) {
                            const mix = grainStrength * (gp / grainDensity);
                            if (gp < grainDensity * 0.5) {
                                r = r + (255 - r) * mix;
                                g = g + (255 - g) * mix;
                                b = b + (255 - b) * mix;
                            } else {
                                r = r * (1 - mix);
                                g = g * (1 - mix);
                                b = b * (1 - mix);
                            }
                        }
                        // Milky frost veil.
                        r = r * (1 - veil) + 255 * veil;
                        g = g * (1 - veil) + 255 * veil;
                        b = b * (1 - veil) + 255 * veil;

                        const idx = (y * sw + x) * 4;
                        destData[idx] = Math.round(r);
                        destData[idx + 1] = Math.round(g);
                        destData[idx + 2] = Math.round(b);
                        destData[idx + 3] = Math.round(a);
                    }
                }
                // Upscale the warped half-resolution image: the
                // smoothing gives the diffusion of frosted glass.
                ctx.drawImage(dest, 0, 0, width, height);
            }

            // Fine frost grain: uniform, low-opacity 1px speckles.
            const density = 0.12 + root.amount * 0.18;
            const grainAlpha = 0.06 + root.amount * 0.10;
            for (let y = 0; y < height; y += 2) {
                for (let x = 0; x < width; x += 2) {
                    if (pseudo(x * 17, y * 19) > density)
                        continue;
                    ctx.fillStyle = "rgba(255,255,255," + grainAlpha + ")";
                    ctx.fillRect(x, y, 1, 1);
                }
            }

            // Soft diffusion vignette: gentle darkening toward the edges.
            const radius = Math.sqrt(width * width + height * height) * 0.52;
            const vg = ctx.createRadialGradient(width / 2, height / 2, radius * 0.18, width / 2, height / 2, radius);
            vg.addColorStop(0, "rgba(0,0,0,0)");
            vg.addColorStop(1, "rgba(0,0,0," + (0.04 + root.amount * 0.12) + ")");
            ctx.fillStyle = vg;
            ctx.fillRect(0, 0, width, height);

            // Edge frost: bright diffused rim only — no dark outer band.
            // Gradients fade to zero — no hard border line.
            const frostBand = 12 + root.amount * 28;
            edgeBand(0, 0, width, frostBand, 0, 0, 0, frostBand, "255,255,255", 0.12 + root.amount * 0.20);
            edgeBand(0, height - frostBand, width, frostBand, 0, height, 0, height - frostBand, "255,255,255", 0.12 + root.amount * 0.20);
            edgeBand(0, 0, frostBand, height, 0, 0, frostBand, 0, "255,255,255", 0.12 + root.amount * 0.20);
            edgeBand(width - frostBand, 0, frostBand, height, width, 0, width - frostBand, 0, "255,255,255", 0.12 + root.amount * 0.20);
        }
        onWidthChanged: root.requestFrostedPaint()
        onHeightChanged: root.requestFrostedPaint()
        onVisibleChanged: if (visible) root.requestFrostedPaint()
        Connections {
            target: root
            function onAmountChanged() { root.requestFrostedPaint(); }
            function onEffectChanged() { root.requestFrostedPaint(); }
            function onFillColorChanged() { root.requestFrostedPaint(); }
            function onImageModeChanged() { root.requestFrostedPaint(); }
        }
    }

    // Uniform veil: the milky body of the frost.
    Rectangle {
        anchors.fill: parent
        visible: false
        color: Qt.rgba(1, 1, 1, 0.05 + root.amount * 0.10)
    }

    // Top gloss: soft light falling from the top edge, as on polished glass.
    // Clear only; frosted gets its own frost rim in frostedCanvas.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Math.max(28, parent.height * 0.24)
        visible: root.effect === "clear"
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.rgba(1, 1, 1, 0.18 + root.amount * 0.16)
            }
            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
        }
    }

    // Edge highlight: thin bright border, like the lit rim of frosted glass.
    // Clear only; frosted gets its own frost rim in frostedCanvas.
    Rectangle {
        anchors.fill: parent
        visible: root.effect === "clear"
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.14 + root.amount * 0.22)
    }

    Canvas {
        id: grainPaint
        anchors.fill: parent
        visible: root.effect === "grain"
        opacity: 0.16 + root.amount * 0.34
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            for (let y = 0; y < height; y += 3) {
                for (let x = 0; x < width; x += 3) {
                    const shade = Math.random();
                    ctx.fillStyle = shade > 0.5
                        ? "rgba(255,255,255," + (0.18 + shade * 0.35) + ")"
                        : "rgba(0,0,0," + (0.18 + (1 - shade) * 0.35) + ")";
                    ctx.fillRect(x, y, 2, 2);
                }
            }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: if (visible) requestPaint()
    }

    Canvas {
        id: vignette
        anchors.fill: parent
        visible: root.effect === "vignette"
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            const radius = Math.sqrt(width * width + height * height) * 0.52;
            const gradient = ctx.createRadialGradient(width / 2, height / 2, radius * 0.18, width / 2, height / 2, radius);
            gradient.addColorStop(0, "rgba(0,0,0,0)");
            gradient.addColorStop(1, "rgba(0,0,0," + (0.25 + root.amount * 0.55) + ")");
            ctx.fillStyle = gradient;
            ctx.fillRect(0, 0, width, height);
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: if (visible) requestPaint()
        Connections {
            target: root
            function onAmountChanged() { if (vignette.visible) vignette.requestPaint(); }
        }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        width: 16 + root.amount * 42
        visible: root.effect === "chromatic"
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Qt.rgba(1, 0.18, 0.28, 0.22 + root.amount * 0.38) }
            GradientStop { position: 1; color: Qt.rgba(1, 0.18, 0.28, 0) }
        }
    }
    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 16 + root.amount * 42
        visible: root.effect === "chromatic"
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Qt.rgba(0.15, 0.85, 1, 0) }
            GradientStop { position: 1; color: Qt.rgba(0.15, 0.85, 1, 0.22 + root.amount * 0.38) }
        }
    }
}