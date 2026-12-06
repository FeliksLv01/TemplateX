Pod::Spec.new do |s|
  s.name = 'TemplateX'
  s.version = '0.1.0'
  s.summary = 'TemplateX JSON template runtime and UIKit renderer'
  s.homepage = 'https://github.com/FeliksLv01/TemplateX'
  s.license = 'Proprietary'
  s.author = 'TemplateX'
  s.source = { :path => '.' }
  s.ios.deployment_target = '15.0'
  s.vendored_frameworks = 'out/apple-sdk/TemplateX.xcframework'
  s.frameworks = 'UIKit'
  s.libraries = 'c++'
end
