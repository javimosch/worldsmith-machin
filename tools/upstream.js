// Loads upstream's generator (no WebGL) from vendor/upstream for reference dumps.
// usage: const WS = await require('./upstream')();
const path = require('path'), url = require('url');
const root = path.resolve(__dirname, '..', 'vendor', 'upstream');
module.exports = async () => {
  const { loadGenerator } = await import(url.pathToFileURL(path.join(root, 'tools/spec-loader.mjs')));
  return loadGenerator(root, /src\/gen\/terrain\/(features|geology|defaults|hydrology)\.js/);
};
