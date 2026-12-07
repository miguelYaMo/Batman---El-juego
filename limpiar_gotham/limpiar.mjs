import { NodeIO } from '@gltf-transform/core';
import { prune } from '@gltf-transform/functions';

const io = new NodeIO();
const doc = await io.read('gotham_by_night.glb');

let quitados = 0;
for (const node of doc.getRoot().listNodes()) {
  if (/^Simu_light/i.test(node.getName())) {
    node.traverse((n) => {
      if (n.getMesh()) { n.setMesh(null); quitados++; }
    });
  }
}
console.log('Mallas de luz quitadas:', quitados);

await doc.transform(prune());
await io.write('gotham_limpio.glb', doc);