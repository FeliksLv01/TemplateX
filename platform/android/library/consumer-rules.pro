-keep class com.templatex.android.TXTemplateEngine {
    native <methods>;
    private boolean postTask(long);
    private boolean postFrameTask(long);
    private float[] measure(byte[], float, int, float, int);
    private void commit(long, byte[], byte[]);
    private boolean applyBatch(byte[]);
    private void operation(long, byte[]);
}
-keep class com.templatex.android.TXTemplateEngine$LogSink {
    private void onLog(int, byte[]);
}
