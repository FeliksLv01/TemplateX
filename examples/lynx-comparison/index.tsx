import { root } from '@lynx-js/react';
import './style.css';

function BorderComparison() {
  return (
    <view className="page">
      <view className="bar">
        <text className="bar-title">TemplateX · Android</text>
        <view className="bar-button"><text>图片样例</text></view>
        <view className="bar-button reset"><text>重置</text></view>
      </view>
      <view className="body">
        <view className="border-root" clip-radius="true">
          <text className="border-text">四角与四边 · Text</text>
          <image
            className="border-image"
            src="https://placehold.co/480x320/2563eb/ffffff.png"
            mode="aspectFill"
          />
          <view className="border-view" />
        </view>
        <text className="caption">View / Text / Image · 四边与四角</text>
        <view className="expression-placeholder" />
      </view>
    </view>
  );
}

root.render(<BorderComparison />);
