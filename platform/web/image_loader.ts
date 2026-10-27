export interface ImageLoader {
  load(url: string, element: HTMLImageElement): () => void;
}

export const browserImageLoader: ImageLoader = {
  load(url, element) {
    element.src = url;
    return () => element.removeAttribute('src');
  },
};
