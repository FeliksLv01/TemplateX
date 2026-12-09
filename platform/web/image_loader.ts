export interface ImageRequestOptions {
  fit?: string;
  placeholder?: string;
}

export interface ImageLoader {
  load(url: string, element: HTMLImageElement, options?: ImageRequestOptions): () => void;
}

export const browserImageLoader: ImageLoader = {
  load(url, element) {
    element.src = url;
    return () => element.removeAttribute('src');
  },
};
