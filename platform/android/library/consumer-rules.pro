-keep class com.templatex.android.TemplateEngine {
    native <methods>;
    private boolean postTask(long);
    private boolean postWorkerTask(long);
    private boolean isWorkerThread();
    private boolean postFrameTask(long);
    private static float[] measure(com.templatex.android.TemplateEngine, byte[], float, int, int, int, float, float, float, int, boolean);
    private void commit(long, byte[], byte[]);
    private boolean applyBatch(java.nio.ByteBuffer);
    private void actions(byte[]);
    private void operation(long, byte[]);
}
-keep class com.templatex.android.TemplateEngine$LogSink {
    private void onLog(int, byte[]);
}
