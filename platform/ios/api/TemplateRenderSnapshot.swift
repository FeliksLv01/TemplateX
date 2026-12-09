import Foundation

public struct TemplateRenderSnapshot: Decodable {
    public struct Node: Decodable {
        public let id: String
        public let type: String
        public let text: String
        public let longPressAction: String?
        public let action: String
        public let disabled: Bool
        public let fontSize: CGFloat
        public let fontWeight: Int
        public let maxLines: Int
        public let textAlign: String?
        public let lineHeight: CGFloat?
        public let letterSpacing: CGFloat?
        public let padding: CGFloat
        public let url: String?
        public let description: String?
        public let fit: String?
        public let placeholder: String?
        public let backgroundColor: String?
        public let color: String?
        public let props: [String: TemplateJSONValue]?
        public let x: CGFloat
        public let y: CGFloat
        public let width: CGFloat
        public let height: CGFloat
    }
    public let revision: UInt64
    public let height: CGFloat
    public let nodes: [Node]
}
