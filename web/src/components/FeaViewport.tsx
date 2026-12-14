import React, { useEffect, useMemo, useRef, useState } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import {
  Camera,
  Eye,
  Grid,
  Maximize2,
  Minimize2,
  Pause,
  Play,
  RotateCcw,
  SlidersHorizontal,
} from 'lucide-react';
import { ColormapKey, colormapGradientCss, sampleColormap } from '../lib/colormaps';
import { Disp3D, Element2D, FeaDataset, FieldKey, formatEngineeringValue, HexElement3D } from '../lib/feaTypes';
import { useFeaDataset } from '../lib/useFeaData';

interface FeaViewportProps {
  datasetFile: string;
  title?: string;
  heightClass?: string;
  defaultField?: FieldKey;
  defaultColormap?: ColormapKey;
  heroMode?: boolean;
  externalModeIndex?: number;
}

interface TriMeshBuild {
  triNodeIndices: number[]; // length = 3 * numTris
  edgePairs: number[]; // length = 2 * numEdges
  is3D: boolean;
  isBar: boolean;
  barSegments: Array<[number, number]>;
}

const HEX_FACES: number[][] = [
  [0, 3, 2, 1],
  [4, 5, 6, 7],
  [0, 1, 5, 4],
  [1, 2, 6, 5],
  [2, 3, 7, 6],
  [3, 0, 4, 7],
];

function getElemNodeList(el: Element2D): number[] {
  if (Array.isArray(el)) return el;
  if (Array.isArray(el.nodes)) return el.nodes;
  if (typeof el.n3 === 'number') return [el.n0, el.n1, el.n2, el.n3];
  return [el.n0, el.n1, el.n2];
}

function getHexNodeList(hex: HexElement3D): number[] {
  if (Array.isArray(hex)) return hex;
  if (Array.isArray(hex.nodes)) return hex.nodes;
  return [hex.n0, hex.n1, hex.n2, hex.n3, hex.n4, hex.n5, hex.n6, hex.n7];
}

function buildMeshTopology(dataset: FeaDataset): TriMeshBuild {
  const triNodeIndices: number[] = [];
  const edgeSet = new Set<string>();
  const edgePairs: number[] = [];
  const addEdge = (a: number, b: number) => {
    const key = a < b ? `${a}_${b}` : `${b}_${a}`;
    if (!edgeSet.has(key)) {
      edgeSet.add(key);
      edgePairs.push(a, b);
    }
  };

  if (dataset.bar_elements && dataset.bar_elements.length > 0) {
    const barSegments: Array<[number, number]> = [];
    for (const seg of dataset.bar_elements) {
      if (seg.length >= 2) {
        barSegments.push([seg[0], seg[1]]);
        addEdge(seg[0], seg[1]);
      }
    }
    return { triNodeIndices, edgePairs, is3D: false, isBar: true, barSegments };
  }

  if (dataset.surface_triangles && dataset.surface_triangles.length > 0) {
    for (const tri of dataset.surface_triangles) {
      if (tri.length >= 3) {
        triNodeIndices.push(tri[0], tri[1], tri[2]);
        addEdge(tri[0], tri[1]);
        addEdge(tri[1], tri[2]);
        addEdge(tri[2], tri[0]);
      }
    }
    return { triNodeIndices, edgePairs, is3D: true, isBar: false, barSegments: [] };
  }

  if (dataset.hex_elements && dataset.hex_elements.length > 0) {
    const faceMap = new Map<string, { count: number; quad: number[] }>();
    for (const rawHex of dataset.hex_elements) {
      const hex = getHexNodeList(rawHex);
      if (hex.length < 8) continue;
      for (const f of HEX_FACES) {
        const quad = [hex[f[0]], hex[f[1]], hex[f[2]], hex[f[3]]];
        const sorted = [...quad].sort((a, b) => a - b).join('_');
        const existing = faceMap.get(sorted);
        if (existing) {
          existing.count += 1;
        } else {
          faceMap.set(sorted, { count: 1, quad });
        }
      }
    }
    for (const { count, quad } of faceMap.values()) {
      if (count === 1) {
        triNodeIndices.push(quad[0], quad[1], quad[2], quad[0], quad[2], quad[3]);
        addEdge(quad[0], quad[1]);
        addEdge(quad[1], quad[2]);
        addEdge(quad[2], quad[3]);
        addEdge(quad[3], quad[0]);
      }
    }
    return { triNodeIndices, edgePairs, is3D: true, isBar: false, barSegments: [] };
  }

  const elements = dataset.elements ?? [];
  for (const raw of elements) {
    const nodes = getElemNodeList(raw);
    if (nodes.length === 8) {
      // Q8 serendipity: corners 0..3, midsides 4..7
      const [n0, n1, n2, n3, n4, n5, n6, n7] = nodes;
      triNodeIndices.push(
        n0, n4, n7,
        n4, n1, n5,
        n5, n2, n6,
        n6, n3, n7,
        n4, n5, n6,
        n4, n6, n7
      );
      addEdge(n0, n4); addEdge(n4, n1);
      addEdge(n1, n5); addEdge(n5, n2);
      addEdge(n2, n6); addEdge(n6, n3);
      addEdge(n3, n7); addEdge(n7, n0);
    } else if (nodes.length === 4) {
      const [n0, n1, n2, n3] = nodes;
      triNodeIndices.push(n0, n1, n2, n0, n2, n3);
      addEdge(n0, n1); addEdge(n1, n2); addEdge(n2, n3); addEdge(n3, n0);
    } else if (nodes.length >= 3) {
      triNodeIndices.push(nodes[0], nodes[1], nodes[2]);
      addEdge(nodes[0], nodes[1]); addEdge(nodes[1], nodes[2]); addEdge(nodes[2], nodes[0]);
    }
  }
  const hasZ = dataset.nodes.some((n) => Math.abs(n.z ?? 0) > 1e-9);
  return { triNodeIndices, edgePairs, is3D: hasZ, isBar: false, barSegments: [] };
}

function computeNodalField(
  dataset: FeaDataset,
  field: FieldKey
): { values: Float64Array; unit: string; label: string } {
  const n = dataset.nodes.length;
  const values = new Float64Array(n);

  if (field === 'temperature' && dataset.temperature && dataset.temperature.length === n) {
    for (let i = 0; i < n; i++) values[i] = dataset.temperature[i];
    return { values, unit: 'C', label: 'Temperature' };
  }

  if (field.startsWith('mode_') && dataset.modes) {
    const idx = Number(field.split('_')[1] ?? '0');
    const mode = dataset.modes[idx];
    if (mode) {
      for (let i = 0; i < n; i++) {
        const d = mode.displacement[i];
        if (d) {
          values[i] = Math.hypot(d.ux, d.uy, d.uz ?? 0);
        }
      }
      return { values, unit: '', label: `${mode.label} (${mode.frequency_hz.toFixed(2)} Hz)` };
    }
  }

  if (field === 'displacement' && dataset.displacement && dataset.displacement.length === n) {
    for (let i = 0; i < n; i++) {
      const d = dataset.displacement[i];
      values[i] = Math.hypot(d.ux, d.uy, d.uz ?? 0);
    }
    return { values, unit: 'm', label: 'Displacement |u|' };
  }

  const nodalStress = dataset.nodalStress;
  if (field === 'von_mises' && nodalStress?.von_mises && nodalStress.von_mises.length === n) {
    for (let i = 0; i < n; i++) values[i] = nodalStress.von_mises[i];
    return { values, unit: 'Pa', label: 'Von Mises Stress' };
  }
  if (field === 'sigma_1' && nodalStress?.sigma_1 && nodalStress.sigma_1.length === n) {
    for (let i = 0; i < n; i++) values[i] = nodalStress.sigma_1[i];
    return { values, unit: 'Pa', label: 'Principal Stress S1' };
  }

  // Fallback: average element stress onto nodes
  const stressKey =
    field === 'sigma_xx' || field === 'sigma_yy' || field === 'sigma_1' ? field : 'von_mises';
  const elemStress = dataset.stress?.[stressKey];
  if (elemStress && elemStress.length > 0) {
    const counts = new Uint32Array(n);
    const elems = dataset.elements ?? dataset.hex_elements ?? [];
    for (let e = 0; e < Math.min(elems.length, elemStress.length); e++) {
      const rawEl = elems[e];
      const nodeList = Array.isArray(rawEl)
        ? rawEl
        : 'n7' in rawEl
        ? getHexNodeList(rawEl as HexElement3D)
        : getElemNodeList(rawEl as Element2D);
      for (const nid of nodeList) {
        if (nid >= 0 && nid < n) {
          values[nid] += elemStress[e];
          counts[nid] += 1;
        }
      }
    }
    for (let i = 0; i < n; i++) {
      if (counts[i] > 0) values[i] /= counts[i];
    }
    const labelMap: Record<string, string> = {
      von_mises: 'Von Mises Stress',
      sigma_xx: 'Stress Sxx',
      sigma_yy: 'Stress Syy',
      sigma_1: 'Principal Stress S1',
    };
    return { values, unit: 'Pa', label: labelMap[stressKey] ?? 'Stress' };
  }

  // Final fallback: displacement magnitude if available
  if (dataset.displacement && dataset.displacement.length === n) {
    for (let i = 0; i < n; i++) {
      const d = dataset.displacement[i];
      values[i] = Math.hypot(d.ux, d.uy, d.uz ?? 0);
    }
    return { values, unit: 'm', label: 'Displacement |u|' };
  }

  return { values, unit: '', label: 'Geometry' };
}

export const FeaViewport: React.FC<FeaViewportProps> = ({
  datasetFile,
  title,
  heightClass = 'h-[440px] lg:h-[560px]',
  defaultField,
  defaultColormap = 'turbo',
  heroMode = false,
  externalModeIndex,
}) => {
  const { data: dataset, loading, error } = useFeaDataset(datasetFile);
  const containerRef = useRef<HTMLDivElement>(null);

  // Detect available fields for this dataset
  const availableFields = useMemo<Array<{ key: FieldKey; label: string }>>(() => {
    if (!dataset) return [];
    const list: Array<{ key: FieldKey; label: string }> = [];
    if (dataset.modes && dataset.modes.length > 0) {
      dataset.modes.forEach((m, idx) => {
        list.push({ key: `mode_${idx}` as FieldKey, label: `${m.label}` });
      });
    }
    if (dataset.nodalStress?.von_mises?.length || dataset.stress?.von_mises?.length) {
      list.push({ key: 'von_mises', label: 'Von Mises' });
    }
    if (dataset.temperature?.length) {
      list.push({ key: 'temperature', label: 'Temperature' });
    }
    if (dataset.displacement?.length && !dataset.modes?.length) {
      list.push({ key: 'displacement', label: 'Displacement' });
    }
    if (dataset.stress?.sigma_xx?.length) {
      list.push({ key: 'sigma_xx', label: 'Sigma xx' });
    }
    if (dataset.stress?.sigma_yy?.length) {
      list.push({ key: 'sigma_yy', label: 'Sigma yy' });
    }
    return list;
  }, [dataset]);

  const [field, setField] = useState<FieldKey>(defaultField ?? 'von_mises');
  const [colormap, setColormap] = useState<ColormapKey>(defaultColormap);
  const [deformSlider, setDeformSlider] = useState<number>(heroMode ? 0.35 : 0.45);
  const [animating, setAnimating] = useState<boolean>(false);
  const [showWireframe, setShowWireframe] = useState<boolean>(!heroMode);
  const [showGhost, setShowGhost] = useState<boolean>(false);
  const [clipAxis, setClipAxis] = useState<'off' | 'x' | 'y' | 'z'>('off');
  const [clipRatio, setClipRatio] = useState<number>(0.5);
  const [isFullscreen, setIsFullscreen] = useState<boolean>(false);
  const [showControls, setShowControls] = useState<boolean>(!heroMode);
  const [probe, setProbe] = useState<{ x: number; y: number; coords: string; value: string } | null>(
    null
  );

  // Sync external mode index if provided (for Modal Analysis page)
  useEffect(() => {
    if (typeof externalModeIndex === 'number') {
      setField(`mode_${externalModeIndex}` as FieldKey);
    }
  }, [externalModeIndex]);

  // Ensure active field exists in dataset
  useEffect(() => {
    if (availableFields.length === 0) return;
    if (!availableFields.some((f) => f.key === field)) {
      if (defaultField && availableFields.some((f) => f.key === defaultField)) {
        setField(defaultField);
      } else {
        setField(availableFields[0].key);
      }
    }
  }, [availableFields, field, defaultField]);

  const topology = useMemo(() => (dataset ? buildMeshTopology(dataset) : null), [dataset]);

  const fieldData = useMemo(() => {
    if (!dataset) return null;
    const res = computeNodalField(dataset, field);
    let min = Infinity;
    let max = -Infinity;
    for (let i = 0; i < res.values.length; i++) {
      const v = res.values[i];
      if (v < min) min = v;
      if (v > max) max = v;
    }
    if (!Number.isFinite(min) || !Number.isFinite(max)) {
      min = 0;
      max = 1;
    }
    return { ...res, min, max };
  }, [dataset, field]);

  // Refs for Three.js live scene updates without recreating WebGL context
  const sceneRefs = useRef<{
    renderer?: THREE.WebGLRenderer;
    scene?: THREE.Scene;
    camera?: THREE.PerspectiveCamera;
    controls?: OrbitControls;
    mesh?: THREE.Mesh;
    wire?: THREE.LineSegments;
    ghost?: THREE.Mesh;
    barGroup?: THREE.Group;
    clipPlane?: THREE.Plane;
    center: THREE.Vector3;
    radius: number;
    baseMaxDisp: number;
    is3D: boolean;
    activeDisp?: Disp3D[];
  }>({
    center: new THREE.Vector3(),
    radius: 1,
    baseMaxDisp: 0,
    is3D: false,
  });

  // Initialize Three.js WebGL scene once per dataset
  useEffect(() => {
    const container = containerRef.current;
    if (!container || !dataset || !topology) return;

    const width = Math.max(container.clientWidth, 300);
    const height = Math.max(container.clientHeight, 260);

    const renderer = new THREE.WebGLRenderer({
      antialias: true,
      alpha: true,
      preserveDrawingBuffer: true,
    });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.setSize(width, height);
    renderer.localClippingEnabled = true;
    container.innerHTML = '';
    container.appendChild(renderer.domElement);

    const scene = new THREE.Scene();

    // Compute bounding box of undeformed nodes
    const box = new THREE.Box3();
    for (const nd of dataset.nodes) {
      box.expandByPoint(new THREE.Vector3(nd.x, nd.y, nd.z ?? 0));
    }
    const center = new THREE.Vector3();
    const size = new THREE.Vector3();
    box.getCenter(center);
    box.getSize(size);
    const radius = Math.max(size.length() * 0.5, 1e-4);

    // Camera
    const camera = new THREE.PerspectiveCamera(40, width / height, radius * 0.005, radius * 80);
    const camDist = radius * 2.35;
    if (topology.is3D) {
      camera.position.set(center.x + camDist * 0.65, center.y + camDist * 0.52, center.z + camDist * 0.72);
    } else {
      camera.position.set(center.x, center.y, center.z + camDist * 1.15);
    }
    camera.lookAt(center);

    const controls = new OrbitControls(camera, renderer.domElement);
    controls.target.copy(center);
    controls.enableDamping = true;
    controls.dampingFactor = 0.07;
    controls.autoRotate = heroMode;
    controls.autoRotateSpeed = 1.4;
    controls.update();

    const stopAutoRotate = () => {
      controls.autoRotate = false;
    };
    controls.addEventListener('start', stopAutoRotate);

    // Studio lighting for crisp 3D depth without harsh glare
    scene.add(new THREE.AmbientLight(0xffffff, 0.78));
    const keyLight = new THREE.DirectionalLight(0xffffff, 0.72);
    keyLight.position.set(center.x + radius * 2.5, center.y + radius * 3.0, center.z + radius * 2.5);
    scene.add(keyLight);
    const fillLight = new THREE.DirectionalLight(0xdbeafe, 0.35);
    fillLight.position.set(center.x - radius * 2.2, center.y - radius * 1.5, center.z - radius * 2.0);
    scene.add(fillLight);

    const clipPlane = new THREE.Plane(new THREE.Vector3(-1, 0, 0), 1e9);

    sceneRefs.current = {
      renderer,
      scene,
      camera,
      controls,
      clipPlane,
      center,
      radius,
      baseMaxDisp: 0,
      is3D: topology.is3D,
    };

    if (topology.isBar) {
      const barGroup = new THREE.Group();
      for (const [a, b] of topology.barSegments) {
        const na = dataset.nodes[a];
        const nb = dataset.nodes[b];
        const pa = new THREE.Vector3(na.x, na.y, na.z ?? 0);
        const pb = new THREE.Vector3(nb.x, nb.y, nb.z ?? 0);
        const dir = new THREE.Vector3().subVectors(pb, pa);
        const len = dir.length();
        const geom = new THREE.CylinderGeometry(radius * 0.025, radius * 0.025, len, 12);
        const mat = new THREE.MeshStandardMaterial({ color: 0x1d4ed8, roughness: 0.35, metalness: 0.1 });
        const cyl = new THREE.Mesh(geom, mat);
        cyl.position.copy(pa).add(pb).multiplyScalar(0.5);
        cyl.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
        barGroup.add(cyl);
      }
      scene.add(barGroup);
      sceneRefs.current.barGroup = barGroup;
    } else {
      // Build non-indexed triangle geometry for crisp shading + clipping + vertex colors
      const triCount = topology.triNodeIndices.length / 3;
      const positions = new Float32Array(triCount * 9);
      const colors = new Float32Array(triCount * 9);

      for (let i = 0; i < topology.triNodeIndices.length; i++) {
        const nid = topology.triNodeIndices[i];
        const nd = dataset.nodes[nid];
        positions[3 * i] = nd.x;
        positions[3 * i + 1] = nd.y;
        positions[3 * i + 2] = nd.z ?? 0;
      }

      const geom = new THREE.BufferGeometry();
      geom.setAttribute('position', new THREE.BufferAttribute(positions, 3));
      geom.setAttribute('color', new THREE.BufferAttribute(colors, 3));
      geom.computeVertexNormals();

      const mat = new THREE.MeshLambertMaterial({
        vertexColors: true,
        side: THREE.DoubleSide,
        clippingPlanes: [],
        polygonOffset: true,
        polygonOffsetFactor: 1,
        polygonOffsetUnits: 1,
      });

      const mesh = new THREE.Mesh(geom, mat);
      scene.add(mesh);
      sceneRefs.current.mesh = mesh;

      // Wireframe overlay
      const wirePos = new Float32Array(topology.edgePairs.length * 3);
      for (let i = 0; i < topology.edgePairs.length; i++) {
        const nd = dataset.nodes[topology.edgePairs[i]];
        wirePos[3 * i] = nd.x;
        wirePos[3 * i + 1] = nd.y;
        wirePos[3 * i + 2] = nd.z ?? 0;
      }
      const wireGeom = new THREE.BufferGeometry();
      wireGeom.setAttribute('position', new THREE.BufferAttribute(wirePos, 3));
      const wireMat = new THREE.LineBasicMaterial({
        color: 0x0f172a,
        transparent: true,
        opacity: 0.24,
        clippingPlanes: [],
      });
      const wire = new THREE.LineSegments(wireGeom, wireMat);
      scene.add(wire);
      sceneRefs.current.wire = wire;

      // Undeformed ghost mesh
      const ghostGeom = geom.clone();
      const ghostMat = new THREE.MeshBasicMaterial({
        color: 0x94a3b8,
        wireframe: true,
        transparent: true,
        opacity: 0.22,
      });
      const ghost = new THREE.Mesh(ghostGeom, ghostMat);
      ghost.visible = false;
      scene.add(ghost);
      sceneRefs.current.ghost = ghost;
    }

    // Resize observer
    const ro = new ResizeObserver(() => {
      if (!container) return;
      const w = Math.max(container.clientWidth, 240);
      const h = Math.max(container.clientHeight, 220);
      camera.aspect = w / h;
      camera.updateProjectionMatrix();
      renderer.setSize(w, h);
    });
    ro.observe(container);

    let rafId = 0;
    const renderLoop = () => {
      rafId = requestAnimationFrame(renderLoop);
      controls.update();
      renderer.render(scene, camera);
    };
    renderLoop();

    return () => {
      cancelAnimationFrame(rafId);
      ro.disconnect();
      controls.removeEventListener('start', stopAutoRotate);
      controls.dispose();
      renderer.dispose();
    };
  }, [dataset, topology, heroMode]);

  // Update vertex colors when field or colormap changes
  useEffect(() => {
    const mesh = sceneRefs.current.mesh;
    if (!mesh || !dataset || !topology || !fieldData) return;

    const colorAttr = mesh.geometry.getAttribute('color') as THREE.BufferAttribute;
    const arr = colorAttr.array as Float32Array;
    const { values, min, max } = fieldData;
    const span = max - min > 1e-18 ? max - min : 1;

    for (let i = 0; i < topology.triNodeIndices.length; i++) {
      const nid = topology.triNodeIndices[i];
      const t = (values[nid] - min) / span;
      const [r, g, b] = sampleColormap(colormap, t);
      arr[3 * i] = r;
      arr[3 * i + 1] = g;
      arr[3 * i + 2] = b;
    }
    colorAttr.needsUpdate = true;
  }, [dataset, topology, fieldData, colormap]);

  // Determine active displacement vector (either modal mode shape or static displacement)
  const activeDisplacement = useMemo<Disp3D[] | undefined>(() => {
    if (!dataset) return undefined;
    if (field.startsWith('mode_') && dataset.modes) {
      const idx = Number(field.split('_')[1] ?? '0');
      return dataset.modes[idx]?.displacement;
    }
    return dataset.displacement;
  }, [dataset, field]);

  // Helper to apply deformation factor (0..1 normalized slider)
  const applyDeformation = (normalizedScale: number) => {
    const refs = sceneRefs.current;
    if (!dataset || !topology || !refs.mesh || !refs.wire) return;

    const disp = activeDisplacement;
    if (!disp || disp.length !== dataset.nodes.length) return;

    let maxD = 0;
    for (const d of disp) {
      const m = Math.hypot(d.ux, d.uy, d.uz ?? 0);
      if (m > maxD) maxD = m;
    }
    const visualFactor = maxD > 1e-15 ? (normalizedScale * refs.radius * 0.22) / maxD : 0;

    const posAttr = refs.mesh.geometry.getAttribute('position') as THREE.BufferAttribute;
    const pArr = posAttr.array as Float32Array;
    for (let i = 0; i < topology.triNodeIndices.length; i++) {
      const nid = topology.triNodeIndices[i];
      const nd = dataset.nodes[nid];
      const d = disp[nid];
      pArr[3 * i] = nd.x + d.ux * visualFactor;
      pArr[3 * i + 1] = nd.y + d.uy * visualFactor;
      pArr[3 * i + 2] = (nd.z ?? 0) + (d.uz ?? 0) * visualFactor;
    }
    posAttr.needsUpdate = true;
    refs.mesh.geometry.computeVertexNormals();

    const wAttr = refs.wire.geometry.getAttribute('position') as THREE.BufferAttribute;
    const wArr = wAttr.array as Float32Array;
    for (let i = 0; i < topology.edgePairs.length; i++) {
      const nid = topology.edgePairs[i];
      const nd = dataset.nodes[nid];
      const d = disp[nid];
      wArr[3 * i] = nd.x + d.ux * visualFactor;
      wArr[3 * i + 1] = nd.y + d.uy * visualFactor;
      wArr[3 * i + 2] = (nd.z ?? 0) + (d.uz ?? 0) * visualFactor;
    }
    wAttr.needsUpdate = true;
  };

  // Apply static deformation slider when not animating
  useEffect(() => {
    if (!animating) {
      applyDeformation(deformSlider);
    }
  }, [deformSlider, animating, activeDisplacement, dataset, topology]);

  // Animation loop for Play/Pause load cycle
  useEffect(() => {
    if (!animating) return;
    let raf = 0;
    const t0 = performance.now();
    const isModal = field.startsWith('mode_');

    const tick = (now: number) => {
      const sec = (now - t0) / 1000;
      const factor = isModal
        ? Math.sin(sec * Math.PI * 1.4) * Math.max(deformSlider, 0.45)
        : (0.5 - 0.5 * Math.cos(sec * Math.PI * 0.9)) * Math.max(deformSlider, 0.5);
      applyDeformation(factor);
      raf = requestAnimationFrame(tick);
    };
    raf = requestAnimationFrame(tick);
    return () => cancelAnimationFrame(raf);
  }, [animating, deformSlider, field, activeDisplacement]);

  // Toggle wireframe, ghost, and 3D clip plane
  useEffect(() => {
    const refs = sceneRefs.current;
    if (refs.wire) refs.wire.visible = showWireframe;
    if (refs.ghost) refs.ghost.visible = showGhost;

    if (refs.mesh && refs.wire && refs.clipPlane && dataset) {
      const mat = refs.mesh.material as THREE.MeshLambertMaterial;
      const wMat = refs.wire.material as THREE.LineBasicMaterial;
      if (clipAxis === 'off') {
        mat.clippingPlanes = [];
        wMat.clippingPlanes = [];
      } else {
        const bMin = dataset.bounds?.min ?? [refs.center.x - refs.radius, refs.center.y - refs.radius, refs.center.z - refs.radius];
        const bMax = dataset.bounds?.max ?? [refs.center.x + refs.radius, refs.center.y + refs.radius, refs.center.z + refs.radius];
        const axIdx = clipAxis === 'x' ? 0 : clipAxis === 'y' ? 1 : 2;
        const cutPos = bMin[axIdx] + (bMax[axIdx] - bMin[axIdx]) * clipRatio;
        const normal = new THREE.Vector3(
          clipAxis === 'x' ? -1 : 0,
          clipAxis === 'y' ? -1 : 0,
          clipAxis === 'z' ? -1 : 0
        );
        refs.clipPlane.set(normal, cutPos);
        mat.clippingPlanes = [refs.clipPlane];
        wMat.clippingPlanes = [refs.clipPlane];
      }
      mat.needsUpdate = true;
      wMat.needsUpdate = true;
    }
  }, [showWireframe, showGhost, clipAxis, clipRatio, dataset]);

  const setCameraPreset = (preset: 'iso' | 'front' | 'top' | 'side' | 'reset') => {
    const { camera, controls, center, radius, is3D } = sceneRefs.current;
    if (!camera || !controls) return;
    const dist = radius * 2.35;
    if (preset === 'front' || (preset === 'reset' && !is3D)) {
      camera.position.set(center.x, center.y, center.z + dist * 1.15);
    } else if (preset === 'top') {
      camera.position.set(center.x, center.y + dist * 1.2, center.z + 0.01);
    } else if (preset === 'side') {
      camera.position.set(center.x + dist * 1.2, center.y, center.z);
    } else {
      camera.position.set(center.x + dist * 0.65, center.y + dist * 0.52, center.z + dist * 0.72);
    }
    controls.target.copy(center);
    controls.update();
  };

  const handleExportPng = () => {
    const { renderer, scene, camera } = sceneRefs.current;
    if (!renderer || !scene || !camera) return;
    renderer.render(scene, camera);
    const dataUrl = renderer.domElement.toDataURL('image/png');
    const link = document.createElement('a');
    link.download = `${datasetFile.replace('.json', '')}_${field}.png`;
    link.href = dataUrl;
    link.click();
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLDivElement>) => {
    const { camera, mesh } = sceneRefs.current;
    const container = containerRef.current;
    if (!camera || !mesh || !container || !dataset || !topology || !fieldData) return;

    const rect = container.getBoundingClientRect();
    const ndc = new THREE.Vector2(
      ((e.clientX - rect.left) / rect.width) * 2 - 1,
      -((e.clientY - rect.top) / rect.height) * 2 + 1
    );
    const raycaster = new THREE.Raycaster();
    raycaster.setFromCamera(ndc, camera);
    const hits = raycaster.intersectObject(mesh, false);
    if (hits.length === 0) {
      setProbe(null);
      return;
    }
    const hit = hits[0];
    if (typeof hit.faceIndex !== 'number') return;
    const nid = topology.triNodeIndices[hit.faceIndex * 3];
    const nd = dataset.nodes[nid];
    const val = fieldData.values[nid];
    setProbe({
      x: e.clientX - rect.left,
      y: e.clientY - rect.top,
      coords: `(${nd.x.toFixed(3)}, ${nd.y.toFixed(3)}${topology.is3D ? `, ${(nd.z ?? 0).toFixed(3)}` : ''})`,
      value: formatEngineeringValue(val, fieldData.unit),
    });
  };

  const wrapperClasses = isFullscreen
    ? 'fixed inset-4 z-50 flex flex-col rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] shadow-2xl'
    : `relative flex flex-col rounded-xl border border-[var(--border-hairline)] bg-[var(--bg-surface)] overflow-hidden ${heightClass}`;

  return (
    <div className={wrapperClasses}>
      {/* Compact Top HUD Header */}
      <div className="flex flex-wrap items-center justify-between gap-2 border-b border-[var(--border-hairline)] bg-[var(--bg-subtle)]/60 px-3 py-2">
        <div className="flex items-center gap-2">
          <span className="inline-block h-2 w-2 rounded-full bg-[var(--status-pass)]" />
          <span className="text-xs font-medium tracking-tight text-[var(--text-primary)]">
            {title ?? 'Interactive WebGL Viewport'}
          </span>
          {dataset?.meta?.num_nodes ? (
            <span className="hidden sm:inline-block rounded border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-1.5 py-0.5 font-mono text-[11px] text-[var(--text-secondary)]">
              {String(dataset.meta.num_nodes)} nodes
            </span>
          ) : null}
        </div>

        <div className="flex items-center gap-1">
          {/* Camera presets */}
          <div className="hidden md:flex items-center rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-0.5">
            {(['iso', 'front', 'top', 'side'] as const).map((preset) => (
              <button
                key={preset}
                type="button"
                onClick={() => setCameraPreset(preset)}
                className="rounded px-2 py-0.5 font-mono text-[11px] uppercase text-[var(--text-secondary)] transition hover:bg-[var(--bg-subtle)] hover:text-[var(--text-primary)] active:scale-[0.98]"
              >
                {preset}
              </button>
            ))}
          </div>

          <button
            type="button"
            title="Reset camera"
            onClick={() => setCameraPreset('reset')}
            className="rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-1.5 text-[var(--text-secondary)] transition hover:text-[var(--text-primary)] active:scale-[0.98]"
          >
            <RotateCcw className="h-3.5 w-3.5" />
          </button>

          <button
            type="button"
            title="Export PNG"
            onClick={handleExportPng}
            className="rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-1.5 text-[var(--text-secondary)] transition hover:text-[var(--text-primary)] active:scale-[0.98]"
          >
            <Camera className="h-3.5 w-3.5" />
          </button>

          <button
            type="button"
            title="Toggle controls"
            onClick={() => setShowControls((s) => !s)}
            className={`rounded-md border border-[var(--border-hairline)] p-1.5 transition active:scale-[0.98] ${
              showControls
                ? 'bg-[var(--accent-primary)] text-white border-transparent'
                : 'bg-[var(--bg-surface)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
            }`}
          >
            <SlidersHorizontal className="h-3.5 w-3.5" />
          </button>

          <button
            type="button"
            title={isFullscreen ? 'Exit fullscreen' : 'Fullscreen'}
            onClick={() => setIsFullscreen((f) => !f)}
            className="rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] p-1.5 text-[var(--text-secondary)] transition hover:text-[var(--text-primary)] active:scale-[0.98]"
          >
            {isFullscreen ? <Minimize2 className="h-3.5 w-3.5" /> : <Maximize2 className="h-3.5 w-3.5" />}
          </button>
        </div>
      </div>

      {/* Collapsible Controls Strip */}
      {showControls && availableFields.length > 0 && (
        <div className="flex flex-wrap items-center gap-3 border-b border-[var(--border-hairline)] bg-[var(--bg-surface)] px-3 py-2 text-xs">
          {/* Field Selector */}
          <div className="flex items-center gap-1 rounded-md border border-[var(--border-hairline)] bg-[var(--bg-subtle)]/50 p-0.5">
            {availableFields.map((f) => (
              <button
                key={f.key}
                type="button"
                onClick={() => setField(f.key)}
                className={`rounded px-2 py-0.5 font-medium transition active:scale-[0.98] ${
                  field === f.key
                    ? 'bg-[var(--bg-surface)] text-[var(--accent-primary)] shadow-xs'
                    : 'text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
                }`}
              >
                {f.label}
              </button>
            ))}
          </div>

          {/* Colormap Selector */}
          <select
            aria-label="Colormap"
            value={colormap}
            onChange={(e) => setColormap(e.target.value as ColormapKey)}
            className="rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-2 py-1 font-mono text-[11px] text-[var(--text-primary)] outline-none"
          >
            <option value="turbo">Turbo</option>
            <option value="viridis">Viridis</option>
            <option value="coolwarm">Coolwarm</option>
          </select>

          {/* Deformation & Animation */}
          {activeDisplacement && (
            <div className="flex items-center gap-2">
              <button
                type="button"
                onClick={() => setAnimating((a) => !a)}
                className="flex items-center gap-1 rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-2 py-1 font-medium text-[var(--text-primary)] transition hover:bg-[var(--bg-subtle)] active:scale-[0.98]"
              >
                {animating ? <Pause className="h-3 w-3" /> : <Play className="h-3 w-3" />}
                <span>{animating ? 'Pause' : 'Animate'}</span>
              </button>
              <label className="flex items-center gap-1.5 text-[11px] text-[var(--text-secondary)]">
                <span>Scale</span>
                <input
                  type="range"
                  min={0}
                  max={1}
                  step={0.05}
                  value={deformSlider}
                  onChange={(e) => setDeformSlider(Number(e.target.value))}
                  className="h-1 w-16 accent-[var(--accent-primary)]"
                />
              </label>
            </div>
          )}

          {/* Wireframe & Ghost */}
          <button
            type="button"
            onClick={() => setShowWireframe((w) => !w)}
            className={`flex items-center gap-1 rounded-md border px-2 py-1 text-[11px] transition active:scale-[0.98] ${
              showWireframe
                ? 'border-[var(--accent-primary)]/40 bg-[var(--accent-primary)]/10 text-[var(--accent-primary)]'
                : 'border-[var(--border-hairline)] text-[var(--text-secondary)]'
            }`}
          >
            <Grid className="h-3 w-3" />
            <span>Mesh</span>
          </button>

          {activeDisplacement && (
            <button
              type="button"
              onClick={() => setShowGhost((g) => !g)}
              className={`flex items-center gap-1 rounded-md border px-2 py-1 text-[11px] transition active:scale-[0.98] ${
                showGhost
                  ? 'border-[var(--accent-primary)]/40 bg-[var(--accent-primary)]/10 text-[var(--accent-primary)]'
                  : 'border-[var(--border-hairline)] text-[var(--text-secondary)]'
              }`}
            >
              <Eye className="h-3 w-3" />
              <span>Ghost</span>
            </button>
          )}

          {/* 3D Clip Plane */}
          {topology?.is3D && (
            <div className="flex items-center gap-1.5">
              <span className="text-[11px] text-[var(--text-secondary)]">Clip</span>
              <select
                aria-label="Section clip axis"
                value={clipAxis}
                onChange={(e) => setClipAxis(e.target.value as 'off' | 'x' | 'y' | 'z')}
                className="rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)] px-1.5 py-0.5 font-mono text-[11px]"
              >
                <option value="off">Off</option>
                <option value="x">X</option>
                <option value="y">Y</option>
                <option value="z">Z</option>
              </select>
              {clipAxis !== 'off' && (
                <input
                  type="range"
                  min={0.05}
                  max={0.95}
                  step={0.02}
                  value={clipRatio}
                  onChange={(e) => setClipRatio(Number(e.target.value))}
                  className="h-1 w-16 accent-[var(--accent-primary)]"
                />
              )}
            </div>
          )}
        </div>
      )}

      {/* WebGL Canvas Area */}
      <div
        className="relative flex-1 min-h-[260px] bg-gradient-to-b from-[var(--bg-canvas)] to-[var(--bg-subtle)]/40 cursor-grab active:cursor-grabbing"
        onPointerMove={handlePointerMove}
        onPointerLeave={() => setProbe(null)}
      >
        <div ref={containerRef} className="h-full w-full" />

        {loading && (
          <div className="absolute inset-0 flex items-center justify-center bg-[var(--bg-surface)]/80 backdrop-blur-xs">
            <span className="font-mono text-xs text-[var(--text-secondary)]">Loading mesh &amp; field data...</span>
          </div>
        )}

        {error && (
          <div className="absolute inset-0 flex items-center justify-center p-4 text-center">
            <span className="rounded-md border border-red-500/30 bg-red-500/10 px-3 py-2 font-mono text-xs text-red-600 dark:text-red-400">
              {error}
            </span>
          </div>
        )}

        {/* Raycast Hover Probe Tooltip */}
        {probe && (
          <div
            className="pointer-events-none absolute z-20 rounded-md border border-[var(--border-hairline)] bg-[var(--bg-surface)]/95 px-2.5 py-1.5 shadow-md backdrop-blur-xs"
            style={{ left: Math.min(probe.x + 14, 260), top: Math.max(probe.y - 42, 8) }}
          >
            <div className="font-mono text-[11px] font-semibold text-[var(--accent-primary)]">
              {probe.value}
            </div>
            <div className="font-mono text-[10px] text-[var(--text-muted)]">{probe.coords} m</div>
          </div>
        )}

        {heroMode && (
          <div className="pointer-events-none absolute right-3 top-3 rounded-full border border-[var(--border-hairline)] bg-[var(--bg-surface)]/85 px-2.5 py-1 font-mono text-[10px] text-[var(--text-secondary)] backdrop-blur-xs">
            Drag to orbit · Scroll to zoom
          </div>
        )}
      </div>

      {/* Scientific Colorbar Footer */}
      {fieldData && !topology?.isBar && (
        <div className="border-t border-[var(--border-hairline)] bg-[var(--bg-surface)] px-3 py-2">
          <div className="flex items-center justify-between text-[11px] font-mono text-[var(--text-secondary)] mb-1">
            <span>{fieldData.label}</span>
            <span className="text-[var(--text-muted)]">
              Min {formatEngineeringValue(fieldData.min, fieldData.unit)} · Max{' '}
              {formatEngineeringValue(fieldData.max, fieldData.unit)}
            </span>
          </div>
          <div
            className="h-2 w-full rounded-full border border-[var(--border-hairline)]"
            style={{ background: colormapGradientCss(colormap) }}
          />
        </div>
      )}
    </div>
  );
};
