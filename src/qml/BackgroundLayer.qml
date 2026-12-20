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
    readonly property bool useBlur: effect === "frosted" || effect === "clear"
    readonly property bool useWarp: effect === "refraction" || effect === "ripple"
    readonly property bool useSplit: effect === "chromatic"
    readonly property bool capture: useBlur || useSplit

    opacity: backgroundOpacity / 100
    clip: true

    function requestWarpPaint() {
        if (warpCanvas.visible)
            warpCanvas.requestPaint();
    }

    function cssColor(color) {
        return "rgba(" + Math.round(color.r * 255) + "," + Math.round(color.g * 255) + ","
            + Math.round(color.b * 255) + "," + color.a + ")";
    }

    Rectangle {
        anchors.fill: parent
        color: root.fillColor
        visible: root.capture && !root.imageMode
    }
    Image {
        anchors.fill: parent
        source: root.imageSource
        fillMode: Image.PreserveAspectCrop
        visible: root.capture && root.imageMode
    }

    Item {
        id: plate
        anchors.fill: parent
        visible: !root.capture && !root.useWarp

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
        Repeater {
            model: (!root.imageMode && (root.effect === "frosted" || root.effect === "clear")) ? 7 : 0
            delegate: Rectangle {
                required property int index
                width: plate.width * 0.55
                height: 36 + index * 16
                radius: height / 2
                rotation: -16
                x: index * plate.width / 8 - 30
                y: index * plate.height / 8
                color: Qt.rgba(1, 1, 1, root.effect === "frosted" ? 0.05 : 0.028)
            }
        }
    }

    Image {
        id: warpImage
        source: root.imageSource
        visible: false
        asynchronous: true
        onStatusChanged: root.requestWarpPaint()
    }

    Canvas {
        id: warpCanvas
        anchors.fill: parent
        visible: root.useWarp
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            if (!root.imageMode) {
                ctx.fillStyle = root.cssColor(root.fillColor);
                ctx.fillRect(0, 0, width, height);
            }

            function drawCover(dx, dy) {
                if (!root.imageMode || warpImage.status !== Image.Ready || warpImage.implicitWidth <= 0)
                    return;
                const scale = Math.max(width / warpImage.implicitWidth, height / warpImage.implicitHeight);
                const dw = warpImage.implicitWidth * scale;
                const dh = warpImage.implicitHeight * scale;
                const ox = (width - dw) / 2 + dx;
                const oy = (height - dh) / 2 + dy;
                ctx.drawImage(warpImage, ox, oy, dw, dh);
            }

            function drawWave(x0, y0, w, h, amp, freq, phase) {
                ctx.beginPath();
                const steps = 40;
                for (let i = 0; i <= steps; ++i) {
                    const t = i / steps;
                    const x = x0 + t * w;
                    const y = y0 + Math.sin(t * Math.PI * 2 * freq + phase) * amp;
                    if (i === 0)
                        ctx.moveTo(x, y);
                    else
                        ctx.lineTo(x, y);
                }
                for (let i = steps; i >= 0; --i) {
                    const t = i / steps;
                    const x = x0 + t * w;
                    const y = y0 + h + Math.sin(t * Math.PI * 2 * freq + phase + 0.8) * amp;
                    ctx.lineTo(x, y);
                }
                ctx.closePath();
                ctx.fill();
            }

            function drawBands(dx, dy) {
                if (root.imageMode)
                    return;
                for (let i = 0; i < 11; ++i) {
                    const y = 28 + i * (height / 11) + dy;
                    const x = (i % 2 === 0 ? -30 : width * 0.18) + dx;
                    // Feathered, wavy light streaks instead of straight bands.
                    const grad = ctx.createLinearGradient(0, y - 10, 0, y + 17);
                    grad.addColorStop(0, "rgba(255,255,255,0)");
                    grad.addColorStop(0.5, "rgba(255,255,255," + (0.05 + root.amount * 0.09) + ")");
                    grad.addColorStop(1, "rgba(255,255,255,0)");
                    ctx.fillStyle = grad;
                    drawWave(x, y - 10, width * 0.78, 27, 8 + root.amount * 16, 2 + i * 0.4, i * 2.1);
                }
            }

            if (root.effect === "refraction") {
                const cols = 72;
                const slice = width / cols;
                for (let i = 0; i < cols; ++i) {
                    const t = cols <= 1 ? 0 : i / (cols - 1);
                    const dx = Math.sin(t * Math.PI * 5) * root.amount * 18;
                    const dy = Math.cos(t * Math.PI * 3) * root.amount * 6;
                    ctx.save();
                    ctx.beginPath();
                    ctx.rect(i * slice, 0, slice + 1, height);
                    ctx.clip();
                    if (root.imageMode) {
                        ctx.fillStyle = "#000000";
                        ctx.fillRect(0, 0, width, height);
                        drawCover(dx, dy);
                    } else {
                        ctx.fillStyle = root.cssColor(root.fillColor);
                        ctx.fillRect(0, 0, width, height);
                        drawBands(dx, dy);
                    }
                    ctx.restore();
                }
            } else if (!root.imageMode) {
                const cx = width / 2;
                const cy = height / 2;
                for (let ring = 0; ring < 9; ++ring) {
                    const base = 48 + ring * 52;
                    // Feathered rings: radial gradients instead of stroked outlines.
                    const grad = ctx.createRadialGradient(cx, cy, Math.max(0, base - 14), cx, cy, base + 14);
                    grad.addColorStop(0, "rgba(255,255,255,0)");
                    grad.addColorStop(0.5, "rgba(255,255,255," + (0.06 + root.amount * 0.10) + ")");
                    grad.addColorStop(1, "rgba(255,255,255,0)");
                    ctx.fillStyle = grad;
                    ctx.fillRect(0, 0, width, height);
                }
            } else {
                const cols = 16;
                const rows = 10;
                const cellW = width / cols;
                const cellH = height / rows;
                for (let row = 0; row < rows; ++row) {
                    for (let col = 0; col < cols; ++col) {
                        const nx = ((col + 0.5) / cols) * 2 - 1;
                        const ny = ((row + 0.5) / rows) * 2 - 1;
                        const dist = Math.sqrt(nx * nx + ny * ny);
                        const wave = Math.sin(dist * 18) * Math.max(0.15, 1 - dist * 0.7) * root.amount * 16;
                        const dx = nx * wave;
                        const dy = ny * wave;
                        ctx.save();
                        ctx.beginPath();
                        ctx.rect(col * cellW, row * cellH, cellW + 1, cellH + 1);
                        ctx.clip();
                        ctx.fillStyle = "#000000";
                        ctx.fillRect(0, 0, width, height);
                        drawCover(dx, dy);
                        ctx.restore();
                    }
                }
            }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: if (visible) requestPaint()
        Connections {
            target: root
            function onAmountChanged() { root.requestWarpPaint(); }
            function onEffectChanged() { root.requestWarpPaint(); }
            function onFillColorChanged() { root.requestWarpPaint(); }
            function onImageModeChanged() { root.requestWarpPaint(); }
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

    MultiEffect {
        anchors.fill: parent
        source: plateGrab
        visible: root.useBlur
        blurEnabled: true
        blurMax: 48
        blur: root.effect === "frosted" ? 0.28 + root.amount * 0.62 : 0.08 + root.amount * 0.28
        saturation: root.effect === "frosted" ? 0.82 : 1
        brightness: root.effect === "frosted" ? 0.04 * root.amount : 0.02 * root.amount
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

    Rectangle {
        anchors.fill: parent
        visible: root.effect === "frosted"
        color: Qt.rgba(1, 1, 1, 0.05 + root.amount * 0.08)
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Math.max(28, parent.height * 0.24)
        visible: root.effect === "clear" || root.effect === "frosted"
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.rgba(1, 1, 1, (root.effect === "clear" ? 0.22 : 0.12) * root.amount)
            }
            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.effect === "clear" || root.effect === "frosted"
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.16 + root.amount * 0.18)
    }

    Canvas {
        id: grainPaint
        anchors.fill: parent
        visible: root.effect === "grain" || root.effect === "frosted"
        opacity: root.effect === "frosted" ? 0.08 + root.amount * 0.12 : 0.16 + root.amount * 0.34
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

    Canvas {
        id: scanPaint
        anchors.fill: parent
        visible: root.effect === "scanlines"
        opacity: 0.4 + root.amount * 0.4
        onPaint: {
            const ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            const period = 16;
            function wave(x0, y0, w, h, amp, freq, phase) {
                ctx.beginPath();
                const steps = 40;
                for (let i = 0; i <= steps; ++i) {
                    const t = i / steps;
                    const x = x0 + t * w;
                    const y = y0 + Math.sin(t * Math.PI * 2 * freq + phase) * amp;
                    if (i === 0)
                        ctx.moveTo(x, y);
                    else
                        ctx.lineTo(x, y);
                }
                for (let i = steps; i >= 0; --i) {
                    const t = i / steps;
                    const x = x0 + t * w;
                    const y = y0 + h + Math.sin(t * Math.PI * 2 * freq + phase + 0.8) * amp;
                    ctx.lineTo(x, y);
                }
                ctx.closePath();
                ctx.fill();
            }
            for (let y = 0; y < height; y += period) {
                // Soft-edged wavy bands instead of hard scanline bars.
                const grad = ctx.createLinearGradient(0, y, 0, y + period);
                grad.addColorStop(0, "rgba(0,0,0,0)");
                grad.addColorStop(0.5, "rgba(0,0,0," + (0.2 + root.amount * 0.3) + ")");
                grad.addColorStop(1, "rgba(0,0,0,0)");
                ctx.fillStyle = grad;
                wave(0, y, width, period * 0.6, 6 + root.amount * 14, 1.5 + (y % 48) * 0.02, y * 0.09);
            }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onVisibleChanged: if (visible) requestPaint()
        Connections {
            target: root
            function onAmountChanged() { if (scanPaint.visible) scanPaint.requestPaint(); }
        }
    }
}
