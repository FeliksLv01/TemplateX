import UIKit

@_implementationOnly import TemplateXCore

final class TXTextMeasureCache {
    static let shared = TXTextMeasureCache()

    struct Key: Hashable {
        // Preserve exact UTF-8 (including combining characters) and undefined Yoga constraints.
        let spec: Data
        let width: UInt32
        let widthMode: Int32
        let height: UInt32
        let heightMode: Int32
    }

    private final class Entry {
        let key: Key
        let size: CGSize
        weak var previous: Entry?
        var next: Entry?
        init(_ key: Key, _ size: CGSize) {
            self.key = key
            self.size = size
        }
    }

    private let lock = NSLock()
    private var entries: [Key: Entry] = [:]
    private var newest: Entry?
    private var oldest: Entry?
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

    func measure(_ key: Key) -> CGSize? {
        lock.lock()
        if let entry = entries[key] {
            unlink(entry)
            promote(entry)
            hits += 1
            lock.unlock()
            return entry.size
        }
        lock.unlock()
        guard let spec = try? JSONDecoder().decode(TXTextSpec.self, from: key.spec) else { return nil }
        let width = key.widthMode == 0 ? 1_000_000 : CGFloat(Float(bitPattern: key.width))
        let size = TXNativeTextLayout(spec: spec, width: width).size
        lock.lock()
        defer { lock.unlock() }
        if let existing = entries[key] {
            unlink(existing)
            promote(existing)
            return existing.size
        }
        let entry = Entry(key, size)
        entries[key] = entry
        promote(entry)
        if entries.count > 512, let victim = oldest {
            unlink(victim)
            entries.removeValue(forKey: victim.key)
        }
        return size
    }
}

let txMeasureText: templatex.TextMeasureCallback = { _, json, width, mode, height, heightMode, outWidth, outHeight in
    guard let json, let outWidth, let outHeight else { return }
    let key = TXTextMeasureCache.Key(
        spec: Data(bytes: json, count: strlen(json)), width: width.bitPattern, widthMode: mode,
        height: height.bitPattern, heightMode: heightMode)
    guard let size = TXTextMeasureCache.shared.measure(key) else { return }
    outWidth.pointee = Float(size.width)
    outHeight.pointee = Float(size.height)
}
