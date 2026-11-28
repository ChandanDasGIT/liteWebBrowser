#pragma once

// What a network request loads. The backend's own list, so no Qt type reaches the backend;
// wrapper/common/requestFilter/requestFilterWrap maps the engine's types onto it.
enum class ResourceType {
    MainFrame,      // the page itself
    SubFrame,       // an iframe
    Stylesheet,
    Script,
    Image,
    Font,
    Media,          // audio / video
    Object,         // <object>, <embed>
    Xhr,            // fetch() / XMLHttpRequest
    WebSocket,
    Ping,           // <a ping>, sendBeacon, CSP reports
    Favicon,
    Worker,         // dedicated, shared and service workers
    Other,
};
