import { browserImageLoader, type ImageLoader } from './image_loader';
import type { LogLevel } from './template_engine';

export interface LogService {
  log(level: LogLevel, message: string): void;
}

export const consoleLogService: LogService = {
  log(level, message) {
    if (level === 'warning') console.warn(message);
    else console.error(message);
  },
};

export interface MonitorService {
  onMetric(name: string, durationMs: number, tags?: Record<string, string>): void;
  onError(domain: string, message: string, context?: Record<string, string>): void;
}

export const ServiceCenter = {
  imageLoader: browserImageLoader,
  logger: null as LogService | null,
  monitor: null as MonitorService | null,
  registerImageLoader(loader: ImageLoader | null) {
    this.imageLoader = loader ?? browserImageLoader;
  },
  registerLogger(logger: LogService | null) {
    this.logger = logger;
  },
  registerMonitor(monitor: MonitorService | null) {
    this.monitor = monitor;
  },
  reset() {
    this.imageLoader = browserImageLoader;
    this.logger = null;
    this.monitor = null;
  },
};

// Host telemetry must not turn a recoverable render error into an engine failure.
export function reportRenderError(message: string) {
  try {
    ServiceCenter.monitor?.onError('render', message);
  } catch {}
}
