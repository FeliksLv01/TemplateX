public struct TemplateActionEvent: Decodable {
    public let type: String
    public let paramsJSON: String
    public let targetID: String
    public let eventType: String

    enum CodingKeys: String, CodingKey {
        case type
        case paramsJSON = "params_json"
        case targetID = "target_id"
        case eventType = "event_type"
    }
}
