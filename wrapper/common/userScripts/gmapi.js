// LiteWeb's Greasemonkey functions for one user script. Runs inside that script's wrapper, in
// LiteWeb's own script world, which the page cannot see. __lw holds the script's file, GM_info, its
// stored values and the functions it was granted. The bridge to LiteWeb (Qt WebChannel) is shared
// by all the scripts of a frame.
var __lwApi = (function () {
    'use strict';
    var file = __lw.file;
    var name = __lw.info.script.name || file;
    var values = __lw.values || {};
    var own = Object.prototype.hasOwnProperty;

    // Qt gives the channel to the top page only: a frame from the same site uses the top page's.
    // Frames from other sites cannot reach it.
    function home() {
        if (typeof qt !== 'undefined' && qt.webChannelTransport) return window;
        try {
            var top = window.top;
            if (top !== window && (top.__litewebGm || (top.qt && top.qt.webChannelTransport))) return top;
        } catch (e) {
        }
        return window;
    }
    var owner = home();
    var shared = owner.__litewebGm;
    if (!shared) {
        shared = owner.__litewebGm = { requests: {}, bridge: null };
        shared.bridge = new Promise(function (resolve, reject) {
            var transport = owner.qt && owner.qt.webChannelTransport;
            if (!transport) {
                reject(new Error('LiteWeb\'s GM functions do not reach frames from another site'));
                return;
            }
            new QWebChannel(transport, function (channel) {
                var bridge = channel.objects.liteweb;
                bridge.requestDone.connect(function (id, result) {
                    var done = shared.requests[id];
                    if (!done) return;
                    delete shared.requests[id];
                    done(result);
                });
                resolve(bridge);
            });
        });
        shared.bridge.catch(function () {});
    }
    function call(fn) {
        return shared.bridge.then(fn);
    }

    // ------------------------------------------------------------ errors

    // "line 12" in the script's own file, or where else the error came from.
    function place(error) {
        var stack = String((error && error.stack) || '');
        var match = /:(\d+):\d+\)?\s*$/m.exec(stack);
        if (!match) return '';
        var line = Number(match[1]);
        if (line >= __lw.scriptStart) return 'line ' + (line - __lw.scriptStart + 1);
        if (line >= __lw.bodyStart) return 'in a @require file';
        return '';
    }
    function report(error) {
        var text = error && error.message !== undefined ? (error.name || 'Error') + ': ' + error.message : String(error);
        var at = place(error);
        if (at) text = at + ': ' + text;
        console.error('[' + name + '] ' + text);
        call(function (bridge) { bridge.reportError(file, text); }).catch(function () {});
    }
    // Wraps a callback of the script so its errors are reported (and still thrown).
    function guard(fn) {
        if (typeof fn !== 'function') return fn;
        return function () {
            try {
                return fn.apply(this, arguments);
            } catch (e) {
                report(e);
                throw e;
            }
        };
    }

    // ------------------------------------------------------------ requests

    function toBase64(bytes) {
        var text = '';
        for (var i = 0; i < bytes.length; i += 0x8000)
            text += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
        return btoa(text);
    }
    function fromBase64(text) {
        var raw = atob(text || '');
        var bytes = new Uint8Array(raw.length);
        for (var i = 0; i < raw.length; ++i) bytes[i] = raw.charCodeAt(i);
        return bytes;
    }
    // The request body as base64 and its type: strings, forms, URLSearchParams, blobs and buffers.
    function encodeBody(data) {
        if (data === undefined || data === null) return Promise.resolve({ body: '', type: '' });
        if (typeof data === 'string')
            return Promise.resolve({ body: toBase64(new TextEncoder().encode(data)), type: 'text/plain;charset=UTF-8' });
        if (data instanceof ArrayBuffer) return Promise.resolve({ body: toBase64(new Uint8Array(data)), type: '' });
        if (ArrayBuffer.isView(data))
            return Promise.resolve({ body: toBase64(new Uint8Array(data.buffer, data.byteOffset, data.byteLength)), type: '' });
        if (typeof Document !== 'undefined' && data instanceof Document)
            return encodeBody(new XMLSerializer().serializeToString(data));
        if (data instanceof FormData || data instanceof URLSearchParams || data instanceof Blob) {
            var response = new Response(data);
            var type = response.headers.get('content-type') || '';
            return response.arrayBuffer().then(function (buffer) {
                return { body: toBase64(new Uint8Array(buffer)), type: type };
            });
        }
        return encodeBody(String(data));
    }
    function parseDocument(text, type) {
        var mime = /xml/i.test(type) && !/html/i.test(type) ? 'application/xml' : 'text/html';
        try {
            return new DOMParser().parseFromString(text, mime);
        } catch (e) {
            return null;
        }
    }

    var counter = 0;
    function xmlHttpRequest(details) {
        details = details || {};
        var id = 'r' + (++counter) + '-' + Math.random().toString(36).slice(2) + Date.now().toString(36);
        var finished = false;
        var url;
        try {
            url = new URL(String(details.url), location.href).href;
        } catch (e) {
            url = String(details.url);
        }
        var responseType = String(details.responseType || '').toLowerCase();

        function fire(handler, response) {
            var fn = details[handler];
            if (typeof fn !== 'function') return;
            try {
                fn.call(control, response);
            } catch (e) {
                report(e);
            }
        }
        function failure(message, status) {
            return {
                readyState: 4, status: status || 0, statusText: '', responseHeaders: '', finalUrl: url,
                responseText: '', response: null, responseXML: null, context: details.context, error: message
            };
        }
        function success(result) {
            var bytes = fromBase64(result.body);
            var headers = result.headers || '';
            var type = details.overrideMimeType || ((/^content-type:\s*([^\r\n]*)/im.exec(headers) || [])[1] || '');
            var charset = (/charset=["']?([\w-]+)/i.exec(type) || [])[1] || 'utf-8';
            var text = null;
            function getText() {
                if (text === null) {
                    try {
                        text = new TextDecoder(charset).decode(bytes);
                    } catch (e) {
                        text = new TextDecoder().decode(bytes);
                    }
                }
                return text;
            }
            var response = {
                readyState: 4, status: result.status, statusText: result.statusText, responseHeaders: headers,
                finalUrl: result.finalUrl || url, context: details.context, responseType: responseType
            };
            Object.defineProperty(response, 'responseText', { enumerable: true, get: getText });
            Object.defineProperty(response, 'responseXML', {
                enumerable: true,
                get: function () { return /(xml|html)/i.test(type) || responseType === 'document' ? parseDocument(getText(), type) : null; }
            });
            Object.defineProperty(response, 'response', {
                enumerable: true,
                get: function () {
                    switch (responseType) {
                    case 'json':
                        try { return JSON.parse(getText()); } catch (e) { return undefined; }
                    case 'arraybuffer':
                        return bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength);
                    case 'blob':
                        return new Blob([bytes], { type: type.split(';')[0] });
                    case 'document':
                        return parseDocument(getText(), type);
                    default:
                        return getText();
                    }
                }
            });
            return response;
        }

        var control = {
            abort: function () {
                if (finished) return;
                finished = true;
                delete shared.requests[id];
                call(function (bridge) { bridge.abortRequest(id); }).catch(function () {});
                var response = failure('aborted');
                fire('onabort', response);
                fire('onloadend', response);
            }
        };

        shared.requests[id] = function (result) {
            if (finished) return;
            finished = true;
            if (result.error) {
                var response = failure(result.message, result.status);
                if (result.error === 'blocked') report(new Error(result.message));
                fire('onreadystatechange', response);
                fire(result.error === 'timeout' ? 'ontimeout' : 'onerror', response);
                fire('onloadend', response);
                return;
            }
            var loaded = success(result);
            fire('onreadystatechange', loaded);
            fire('onload', loaded);
            fire('onloadend', loaded);
        };

        encodeBody(details.data).then(function (body) {
            if (finished) return;
            var headers = {};
            var hasType = false;
            if (details.headers)
                for (var key in details.headers) {
                    if (!own.call(details.headers, key)) continue;
                    headers[key] = String(details.headers[key]);
                    if (key.toLowerCase() === 'content-type') hasType = true;
                }
            if (body.type && !hasType) headers['Content-Type'] = body.type;
            return call(function (bridge) {
                bridge.request(id, file, location.href, {
                    method: String(details.method || 'GET').toUpperCase(),
                    url: url,
                    headers: headers,
                    body: body.body,
                    timeout: Number(details.timeout) || 0,
                    anonymous: !!details.anonymous,
                    redirect: String(details.redirect || 'follow'),
                    user: details.user ? String(details.user) : '',
                    password: details.password ? String(details.password) : ''
                });
            });
        }).catch(function (e) {
            var done = shared.requests[id];
            if (!done) return;
            delete shared.requests[id];
            done({ error: 'network', message: String((e && e.message) || e) });
        });
        return control;
    }
    // GM.xmlHttpRequest: the same, as a promise (resolved on load, rejected on error, timeout, abort).
    function xmlHttpRequestPromise(details) {
        details = details || {};
        var control = null;
        var promise = new Promise(function (resolve, reject) {
            var copy = Object.assign({}, details);
            copy.onload = function (response) {
                if (typeof details.onload === 'function') details.onload.call(this, response);
                resolve(response);
            };
            ['onerror', 'ontimeout', 'onabort'].forEach(function (handler) {
                copy[handler] = function (response) {
                    if (typeof details[handler] === 'function') details[handler].call(this, response);
                    reject(response);
                };
            });
            control = xmlHttpRequest(copy);
        });
        promise.abort = function () { if (control) control.abort(); };
        return promise;
    }

    // ------------------------------------------------------------ page

    function whenRoot(fn) {
        if (document.documentElement) {
            fn();
            return;
        }
        new MutationObserver(function (changes, observer) {
            if (!document.documentElement) return;
            observer.disconnect();
            fn();
        }).observe(document, { childList: true });
    }
    function addStyle(css) {
        var style = document.createElement('style');
        style.textContent = String(css);
        whenRoot(function () { (document.head || document.documentElement).appendChild(style); });
        return style;
    }
    function addElement(parent, tag, attributes) {
        if (typeof parent === 'string') {
            attributes = tag;
            tag = parent;
            parent = null;
        }
        var element = document.createElement(tag);
        if (attributes)
            for (var key in attributes) {
                if (!own.call(attributes, key)) continue;
                if (key === 'textContent') element.textContent = attributes[key];
                else element.setAttribute(key, attributes[key]);
            }
        var head = /^(script|link|style|meta)$/i.test(tag);
        whenRoot(function () {
            var into = parent || (head ? document.head || document.documentElement : document.body || document.documentElement);
            into.appendChild(element);
        });
        return element;
    }

    // ------------------------------------------------------------ values

    function copy(value) {
        return value === undefined ? undefined : JSON.parse(JSON.stringify(value));
    }
    function getValue(key, fallback) {
        key = String(key);
        return own.call(values, key) ? copy(values[key]) : fallback;
    }
    function deleteValue(key) {
        key = String(key);
        delete values[key];
        call(function (bridge) { bridge.setValue(file, key, ''); }).catch(function () {});
    }
    function setValue(key, value) {
        key = String(key);
        var json = value === undefined ? undefined : JSON.stringify(value);
        if (json === undefined) {
            deleteValue(key);
            return;
        }
        values[key] = JSON.parse(json);
        call(function (bridge) { bridge.setValue(file, key, json); }).catch(function () {});
    }
    function listValues() {
        return Object.keys(values);
    }
    function getValues(keys) {
        var out = {};
        if (Array.isArray(keys)) {
            keys.forEach(function (key) { if (own.call(values, String(key))) out[key] = copy(values[String(key)]); });
        } else if (keys && typeof keys === 'object') {
            for (var key in keys) if (own.call(keys, key)) out[key] = getValue(key, keys[key]);
        }
        return out;
    }
    function setValues(object) {
        for (var key in object) if (own.call(object, key)) setValue(key, object[key]);
    }
    function deleteValues(keys) {
        (keys || []).forEach(deleteValue);
    }

    // ------------------------------------------------------------ browser

    function setClipboard(data, info) {
        var type = typeof info === 'string' ? info : info && (info.mimetype || info.type) || '';
        var html = /html/i.test(type);
        call(function (bridge) { bridge.setClipboard(file, String(data), html); }).catch(function () {});
    }
    function openInTab(address, options) {
        var background = typeof options === 'boolean' ? options : !(options && options.active);
        var target;
        try {
            target = new URL(String(address), location.href).href;
        } catch (e) {
            target = String(address);
        }
        call(function (bridge) { bridge.openInTab(file, target, background); }).catch(function () {});
        return { closed: false, onclose: null, close: function () {} };
    }

    function promised(fn) {
        return function () {
            try {
                return Promise.resolve(fn.apply(null, arguments));
            } catch (e) {
                return Promise.reject(e);
            }
        };
    }

    var api = {
        info: __lw.info,
        report: report,
        guard: guard,
        xmlHttpRequest: xmlHttpRequest,
        addStyle: addStyle,
        addElement: addElement,
        log: console.log.bind(console),
        getValue: getValue,
        setValue: setValue,
        deleteValue: deleteValue,
        listValues: listValues,
        getValues: getValues,
        setValues: setValues,
        deleteValues: deleteValues,
        setClipboard: setClipboard,
        openInTab: openInTab
    };
    // GM.*: the granted functions; the ones that answer give promises, as in Greasemonkey 4.
    var dotted = {
        xmlHttpRequest: xmlHttpRequestPromise,
        getValue: promised(getValue),
        setValue: promised(setValue),
        deleteValue: promised(deleteValue),
        listValues: promised(listValues),
        getValues: promised(getValues),
        setValues: promised(setValues),
        deleteValues: promised(deleteValues),
        setClipboard: promised(setClipboard)
    };
    api.GM = { info: __lw.info };
    __lw.granted.forEach(function (fn) { api.GM[fn] = dotted[fn] || api[fn]; });

    // Errors in the script's timers and events (not only while it first runs) are reported too.
    // The source carries "//# sourceURL=<__lw.marker>", so its errors name it.
    window.addEventListener('error', function (event) {
        if (event.filename === __lw.marker) report(event.error || event.message);
    });
    window.addEventListener('unhandledrejection', function (event) {
        var reason = event.reason;
        if (reason && String(reason.stack || '').indexOf(__lw.marker) >= 0) report(reason);
    });
    return api;
})();
