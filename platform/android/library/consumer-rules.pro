-keep class com.templatex.android.Runtime {
    native <methods>;
    private boolean postTask(long);
    private boolean postFrameTask(long);
    private float[] measure(byte[], float, int, float, int);
    private void commit(long, byte[], byte[]);
    private boolean applyBatch(byte[]);
    private void operation(long, byte[]);
}
-keep class com.templatex.android.Runtime$LogSink {
    private void onLog(int, byte[]);
}
