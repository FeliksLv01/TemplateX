# Host logging

`SetLogFunction` installs one process-wide callback. It is independent of
rendering instances and operation-result callbacks:

```cpp
templatex::SetLogFunction([logger](templatex::LogLevel level,
                                  std::string_view message) {
  // logger owns the host resource and supports concurrent calls.
  // Copy message if the host queues it for later processing.
  logger->Write(level, message);
});
// Disable new emissions; already-started callbacks are allowed to finish.
templatex::SetLogFunction({});
```

Only warning/error levels exist. With no callback, TemplateX emits nothing.
The callback runs on the emitting thread and must return promptly without
throwing. Captured resources remain alive for in-flight calls after replacement
or removal. Do not capture raw host resources whose lifetime is shorter than
those calls. Registration holds no lock while invoking or releasing the host
callback. Recursive logging on the same thread is ignored.

TemplateAssembler failures currently emit error messages without changing their returned
operation result. This is a Core C++ entry point. Swift/JNI/WASM registration and
Yoga log forwarding are planned with their respective platform/layout migration;
they are not implemented by this API alone.
