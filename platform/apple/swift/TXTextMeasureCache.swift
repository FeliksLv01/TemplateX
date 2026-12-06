import UIKit

@_implementationOnly import TemplateXCore

final class TXTextMeasureCache {
    static let shared = TXTextMeasureCache()

    struct Key: Hashable {
        // Preserve exact UTF-8 (including combining characters) and undefined Yoga constraints.
        let textHash: UInt64
        let fontSize: Float
        let fontWeight: Int32
        let maxLines: Int32
        let alignment: UInt8
        let lineHeight: Float
        let letterSpacing: Float
        let width: UInt32
        let widthMode: Int32
        let height: UInt32
        let heightMode: Int32
    }

    private final class Entry {
        let key: Key
        let text: Data
        let size: CGSize
        weak var previous: Entry?
        var next: Entry?
        init(_ key: Key, _ bytes: UnsafeBufferPointer<UInt8>, _ size: CGSize) {
            self.key = key
            self.text = Data(buffer: bytes)
            self.size = size
        }
    }

    private let lock = NSLock()
    private var entries: [Key: [Entry]] = [:]
    private var newest: Entry?
    private var oldest: Entry?
    private var count = 0
    private var hits = 0
    var hitCount: Int {
        lock.lock()
        defer { lock.unlock() }
        return hits
    }

    private func unlink(_ entry: Entry) {
        entry.previous?.next = entry.next
        entry.next?.previous = entry.previous
        if newest === entry { newest = entry.next }
        if oldest === entry { oldest = entry.previous }
    }

    private func promote(_ entry: Entry) {
        entry.previous = nil
        entry.next = newest
        newest?.previous = entry
        newest = entry
        if oldest == nil { oldest = entry }
    }

    private func lookup(_ key: Key, _ bytes: UnsafeBufferPointer<UInt8>) -> Entry? {
        entries[key]?.first { entry in
            guard entry.text.count == bytes.count else { return false }
            return bytes.isEmpty
                || entry.text.withUnsafeBytes { memcmp($0.baseAddress!, bytes.baseAddress!, bytes.count) == 0 }
        }
    }

    func measure(_ key: Key, _ bytes: UnsafeBufferPointer<UInt8>) -> CGSize {
        lock.lock()
        if let entry = lookup(key, bytes) {
            unlink(entry)
            promote(entry)
            hits += 1
            lock.unlock()
            return entry.size
        }
        lock.unlock()
        let spec = TXTextSpec(
            text: String(decoding: bytes, as: UTF8.self),
            fontSize: CGFloat(key.fontSize), fontWeight: Int(key.fontWeight),
            maxLines: Int(key.maxLines),
            textAlign: key.alignment == TXTextCenter.rawValue
                ? "center" : key.alignment == TXTextRight.rawValue ? "right" : "left",
            lineHeight: CGFloat(key.lineHeight), letterSpacing: CGFloat(key.letterSpacing), color: nil)
        let width = key.widthMode == 0 ? 1_000_000 : CGFloat(Float(bitPattern: key.width))
        let size = TXNativeTextLayout(spec: spec, width: width).size
        lock.lock()
        defer { lock.unlock() }
        if let existing = lookup(key, bytes) {
            unlink(existing)
            promote(existing)
            return existing.size
        }
        let entry = Entry(key, bytes, size)
        entries[key, default: []].append(entry)
        count += 1
        promote(entry)
        if count > 512, let victim = oldest {
            unlink(victim)
            entries[victim.key]?.removeAll { $0 === victim }
            if entries[victim.key]?.isEmpty == true { entries.removeValue(forKey: victim.key) }
            count -= 1
        }
        return size
    }
}

let txMeasureText: TXTypedTextMeasurer = { _, request, width, mode, height, heightMode, outWidth, outHeight in
    guard let spec = request?.pointee, let text = spec.text, let outWidth, let outHeight else { return }
    let bytes = UnsafeBufferPointer(
        start: UnsafeRawPointer(text).assumingMemoryBound(to: UInt8.self), count: spec.text_length)
    if spec.rich != 0 {
        guard let spans = try? JSONDecoder().decode([TXRichSpan].self, from: Data(bytes)) else { return }
        let content = TXRichContent(
            spans: spans, size: CGFloat(spec.font_size), weight: Int(spec.font_weight), color: "",
            align: spec.text_align == 1 ? "center" : spec.text_align == 2 ? "right" : "left",
            lineHeight: CGFloat(spec.line_height), spacing: CGFloat(spec.letter_spacing), maxLines: Int(spec.max_lines))
        let measured = content.measure(width: mode == 0 ? 1_000_000 : CGFloat(width))
        outWidth.pointee = Float(measured.width)
        outHeight.pointee = Float(measured.height)
        return
    }
    let hash = bytes.reduce(UInt64(0xcbf2_9ce4_8422_2325)) { ($0 ^ UInt64($1)) &* 0x100_0000_01b3 }
    let key = TXTextMeasureCache.Key(
        textHash: hash, fontSize: spec.font_size, fontWeight: spec.font_weight,
        maxLines: spec.max_lines, alignment: spec.text_align, lineHeight: spec.line_height,
        letterSpacing: spec.letter_spacing,
        width: mode == 0 ? 0 : width.bitPattern, widthMode: mode,
        height: heightMode == 0 ? 0 : height.bitPattern, heightMode: heightMode)
    let size = TXTextMeasureCache.shared.measure(key, bytes)
    outWidth.pointee = Float(size.width)
    outHeight.pointee = Float(size.height)
}
