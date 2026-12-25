import * as THREE from './vendor/three.module.js';
import { RGBELoader } from './vendor/RGBELoader.js';
import { GLTFLoader } from './vendor/GLTFLoader.js';

const clamp = THREE.MathUtils.clamp;
const lerp = THREE.MathUtils.lerp;

const MATERIAL_STYLES = {
  brass:        { color: '#e1b65c', metalness: 1.0,  roughness: 0.23, clearcoat: 0.18, opacity: 1.0, transparent: false, emissive: '#000000', emissiveIntensity: 0.0 },
  crystal:      { color: '#d7f1ff', metalness: 0.15, roughness: 0.06, clearcoat: 1.0,  opacity: 0.78, transparent: true, emissive: '#3a7da0', emissiveIntensity: 0.15 },
  bronze:       { color: '#b47440', metalness: 0.96, roughness: 0.30, clearcoat: 0.12, opacity: 1.0, transparent: false, emissive: '#000000', emissiveIntensity: 0.0 },
  tibetan_gold: { color: '#cf9b3c', metalness: 0.92, roughness: 0.36, clearcoat: 0.10, opacity: 1.0, transparent: false, emissive: '#221400', emissiveIntensity: 0.08 },
  dark_iron:    { color: '#5c6066', metalness: 0.88, roughness: 0.42, clearcoat: 0.08, opacity: 1.0, transparent: false, emissive: '#000000', emissiveIntensity: 0.0 },
  sleigh_silver:{ color: '#dce4ec', metalness: 1.0,  roughness: 0.14, clearcoat: 0.35, opacity: 1.0, transparent: false, emissive: '#000000', emissiveIntensity: 0.0 },
  celestial:    { color: '#cde8ff', metalness: 0.72, roughness: 0.12, clearcoat: 0.80, opacity: 0.92, transparent: true, emissive: '#386f94', emissiveIntensity: 0.28 }
};

export class BellScene {
  constructor(stage, buttons, onStatus = () => {}) {
    this.stage = stage;
    this.buttons = buttons;
    // Quiet, so that the brass stays the brightest thing on the table
    this.colors = Array.from({ length: 16 }, (_, i) => ['#7d5a4a', '#84704a', '#5f6e52', '#4f6a68', '#566379', '#6b5c74', '#7a5a62', '#6d6757'][i % 8]);
    this.onStatus = onStatus;
    this.bells = [];
    this.hands = [];
    this.active = true;
    this.dirty = 120;
    this.frame = 0;
    this.last = 0;
    this.bellCount = 0;
    this.view = { yaw: 0, tilt: 0.71, zoom: 1 };
    this.lighting = 0;
    this.targetLighting = 0;
    this.dspStrikes = new Array(16).fill(0);
    this.dspHeld = new Array(16).fill(false);
    this.dspEnergy = new Array(16).fill(0);
    this.sideLastBell = [-1, -1];

    this.renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false, powerPreference: 'high-performance' });
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 0.96;
    this.renderer.shadowMap.enabled = true;
    this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    this.renderer.domElement.className = 'room-canvas';
    this.renderer.domElement.setAttribute('aria-hidden', 'true');
    stage.prepend(this.renderer.domElement);

    this.scene = new THREE.Scene();
    this.scene.background = new THREE.Color('#3c443b');
    this.scene.fog = new THREE.Fog('#3c443b', 17, 35);
    this.camera = new THREE.PerspectiveCamera(39, 1, 0.1, 70);

    this.ambient = new THREE.HemisphereLight('#e4eef6', '#433022', 0.75);
    this.scene.add(this.ambient);

    const sun = new THREE.DirectionalLight('#fff0d5', 2.4);
    sun.position.set(-3, 7, 4);
    sun.castShadow = true;
    sun.shadow.mapSize.set(2048, 2048);
    Object.assign(sun.shadow.camera, { left: -7, right: 7, top: 6, bottom: -6, near: 0.1, far: 22 });
    sun.shadow.bias = -0.0003;
    sun.shadow.normalBias = 0.025;
    sun.shadow.radius = 3;
    this.scene.add(sun);
    this.sun = sun;

    const fill = new THREE.DirectionalLight('#b7d4ff', 0.65);
    fill.position.set(5, 4, -3);
    this.scene.add(fill);
    this.fill = fill;

    this.strikeLights = Array.from({ length: 3 }, () => {
      const light = new THREE.PointLight('#ffd297', 0, 3.2, 2);
      this.scene.add(light);
      return light;
    });
    this.nextLight = 0;

    this.textureLoader = new THREE.TextureLoader();
    this.buildRoom();
    this.buildBells();
    this.loadHands();
    this.loadEnvironment();

    this.resizeObserver = new ResizeObserver(() => this.resize());
    this.resizeObserver.observe(stage);

    this.renderer.domElement.addEventListener('webglcontextlost', e => {
      e.preventDefault();
      this.contextLost = true;
      stage.classList.remove('scene-ready', 'looking');
      stage.classList.add('scene-unavailable');
      for (const b of buttons) b.removeAttribute('style');
      this.onStatus('2D fallback');
    });

    stage.classList.add('scene-ready');
    this.setBellCount(8);
    this.resize();
    this.wake();
  }

  mesh(geometry, material, parent = this.scene) {
    const m = new THREE.Mesh(geometry, material);
    m.castShadow = true;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  }

  box(w, h, d, x, y, z, material, parent = this.scene) {
    const m = this.mesh(new THREE.BoxGeometry(w, h, d), material, parent);
    m.position.set(x, y, z);
    return m;
  }

  material(color, roughness = 0.5, metalness = 0) {
    return new THREE.MeshStandardMaterial({ color, roughness, metalness });
  }

  texture(url, color = false) {
    const t = this.textureLoader.load(url, () => this.wake());
    t.wrapS = t.wrapT = THREE.RepeatWrapping;
    t.anisotropy = Math.min(8, this.renderer.capabilities.getMaxAnisotropy());
    if (color) t.colorSpace = THREE.SRGBColorSpace;
    return t;
  }

  buildRoom() {
    const wood = this.texture('./textures/wood-color.jpg', true);
    const normal = this.texture('./textures/wood-normal.jpg');
    const rough = this.texture('./textures/wood-rough.jpg');
    for (const t of [wood, normal, rough]) t.repeat.set(1.7, 1.05);
    const oak = new THREE.MeshStandardMaterial({
      map: wood, normalMap: normal, normalScale: new THREE.Vector2(0.3, 0.3),
      roughnessMap: rough, roughness: 0.63, color: '#a5a392'
    });
    this.box(9.6, 0.22, 6.7, 0, -0.125, 0.25, oak);
    const trim = this.material('#332317', 0.37);
    this.box(9.65, 0.075, 6.74, 0, -0.26, 0.25, trim);
    for (const x of [-4.1, 4.1]) {
      for (const z of [-2.4, 2.8]) this.box(0.24, 2, 0.24, x, -1.3, z, trim);
    }

    const plaster = this.material('#b7ad95', 0.98);
    const panels = this.material('#33483e', 0.65);
    const gold = this.material('#ac8b49', 0.3, 0.75);
    this.box(16, 8, 0.2, 0, 2, -5, plaster);
    this.sideWalls = [-7, 7].map(x => this.box(0.2, 8, 15, x, 2, 0, plaster));
    this.box(16, 2, 0.28, 0, -0.5, -4.84, panels);
    this.box(16, 0.1, 0.35, 0, 0.52, -4.8, gold);
    for (let x = -7; x <= 7; x += 1.4) {
      this.box(0.045, 1.7, 0.06, x, -0.45, -4.65, gold);
      this.box(1.2, 0.045, 0.06, x + 0.67, 0.25, -4.65, gold);
    }
    const floor = this.material('#473c2c', 0.9);
    this.box(16, 0.15, 16, 0, -2.4, 0, floor);

    const windowFrame = this.material('#ded7c0', 0.48);
    const windowGlow = new THREE.MeshBasicMaterial({ color: '#cbdbe2' });
    this.windowGlow = windowGlow;
    this.box(3.5, 3.3, 0.14, -3.65, 2.55, -4.72, windowFrame);
    this.box(3.15, 2.98, 0.05, -3.65, 2.55, -4.6, windowGlow);
    this.box(0.11, 3.1, 0.12, -3.65, 2.55, -4.5, windowFrame);
    this.box(3.3, 0.1, 0.12, -3.65, 2.55, -4.5, windowFrame);
    this.box(3.7, 0.18, 0.5, -3.65, 0.92, -4.45, windowFrame);

    const artCanvas = document.createElement('canvas');
    artCanvas.width = 512;
    artCanvas.height = 384;
    const a = artCanvas.getContext('2d');
    a.fillStyle = '#d3c3a0';
    a.fillRect(0, 0, 512, 384);
    a.fillStyle = '#514637';
    a.font = 'italic 36px Georgia';
    a.textAlign = 'center';
    a.fillText('Cantus in nocte', 256, 72);
    for (let s = 0; s < 3; s++) {
      for (let j = 0; j < 5; j++) a.fillRect(42, 115 + s * 75 + j * 7, 428, 1);
      for (let j = 0; j < 12; j++) {
        const x = 55 + j * 34;
        const y = 122 + s * 75 + ((j * 13) % 29);
        a.beginPath();
        a.ellipse(x, y, 5, 3, -0.2, 0, Math.PI * 2);
        a.fill();
        a.fillRect(x + 4, y - 24, 1, 24);
      }
    }
    const art = new THREE.CanvasTexture(artCanvas);
    art.colorSpace = THREE.SRGBColorSpace;
    this.box(2.5, 1.9, 0.12, 0.6, 2.35, -4.66, trim);
    this.box(2.32, 1.72, 0.02, 0.6, 2.35, -4.58, new THREE.MeshStandardMaterial({ map: art, roughness: 1 }));

    this.box(2.4, 1.4, 0.8, 4, -1.6, -4.1, trim);
    this.box(2.55, 0.12, 0.95, 4, -0.84, -4.1, oak);

    const lampBase = this.mesh(new THREE.CylinderGeometry(0.3, 0.36, 0.08, 32), gold);
    lampBase.position.set(4, -0.72, -4);
    const stem = this.mesh(new THREE.CylinderGeometry(0.045, 0.07, 1.3, 20), gold);
    stem.position.set(4, -0.05, -4);
    const shadeMat = new THREE.MeshStandardMaterial({
      color: '#dbc59b', emissive: '#ffb352', emissiveIntensity: 0.35, side: THREE.DoubleSide, roughness: 1
    });
    const shade = this.mesh(new THREE.CylinderGeometry(0.38, 0.68, 0.65, 40, 1, true), shadeMat);
    shade.position.set(4, 0.72, -4);
    const lamp = new THREE.PointLight('#ffbf75', 12, 8, 2);
    lamp.position.set(4, 0.6, -4);
    this.scene.add(lamp);
    this.lamp = lamp;
    this.shade = shadeMat;
  }

  buildBells() {
    const profile = [
      [0.12, 0.95], [0.21, 0.91], [0.27, 0.8], [0.3, 0.64], [0.34, 0.43],
      [0.43, 0.22], [0.53, 0.075], [0.55, 0.04], [0.55, 0.018], [0.525, 0],
      [0.49, 0.018], [0.475, 0.065], [0.39, 0.22], [0.3, 0.44], [0.26, 0.65],
      [0.23, 0.79], [0.17, 0.85], [0.12, 0.85]
    ].map(p => new THREE.Vector2(...p));

    const geo = new THREE.LatheGeometry(profile, 64);
    this.bellMaterial = new THREE.MeshPhysicalMaterial({
      color: '#e1b65c', metalness: 1, roughness: 0.23, clearcoat: 0.18,
      clearcoatRoughness: 0.25, envMapIntensity: 1.25
    });

    const c = document.createElement('canvas');
    c.width = 256;
    c.height = 256;
    const ctx = c.getContext('2d');
    ctx.fillStyle = '#929292';
    ctx.fillRect(0, 0, 256, 256);
    let seed = 913;
    for (let i = 0; i < 3200; i++) {
      seed = (seed * 1664525 + 1013904223) >>> 0;
      const y = seed % 256;
      ctx.strokeStyle = `rgba(255,255,255,${0.03 + (seed % 20) / 300})`;
      ctx.beginPath();
      ctx.moveTo(seed % 256, y);
      ctx.lineTo((seed % 256) + 15 + (seed % 35), y);
      ctx.stroke();
    }
    const micro = new THREE.CanvasTexture(c);
    micro.wrapS = micro.wrapT = THREE.RepeatWrapping;
    micro.repeat.set(3, 2);
    this.bellMaterial.bumpMap = micro;
    this.bellMaterial.bumpScale = 0.003;

    const dark = this.material('#241b15', 0.45);
    const brass = this.material('#bb984e', 0.25, 0.9);
    this.trimBrassMaterial = brass;

    for (let i = 0; i < this.buttons.length; i++) {
      const group = new THREE.Group();
      const body = new THREE.Group();
      group.add(body);
      this.scene.add(group);
      const home = new THREE.Vector3(((i % 4) - 1.5) * 1.95, 0, i < 4 ? 1.28 : -1.35);
      group.position.copy(home);

      const size = 1 - (i % 4) * 0.025;
      const bell = this.mesh(geo, this.bellMaterial, body);
      bell.scale.set(size, 1, size);

      const cap = this.mesh(new THREE.CylinderGeometry(0.14, 0.19, 0.12, 32), brass, body);
      cap.position.y = 0.96;

      const handle = this.mesh(new THREE.CapsuleGeometry(0.105, 0.68, 6, 24), dark, body);
      handle.position.y = 1.43;

      const band = this.mesh(
        new THREE.CylinderGeometry(0.111, 0.111, 0.25, 32),
        new THREE.MeshPhysicalMaterial({ color: this.colors[i], roughness: 0.32, clearcoat: 0.5 }),
        body
      );
      band.position.y = 1.56;

      const top = this.mesh(new THREE.SphereGeometry(0.11, 24, 12), dark, body);
      top.scale.y = 0.45;
      top.position.y = 1.88;

      const clapper = this.mesh(new THREE.SphereGeometry(0.1, 20, 12), brass, body);
      clapper.position.set(0, 0.19, 0);
      const rod = this.mesh(new THREE.CylinderGeometry(0.018, 0.018, 0.58, 10), dark, body);
      rod.position.y = 0.53;

      for (const y of [0.13, 0.155]) {
        const ring = this.mesh(new THREE.TorusGeometry(0.49 - y * 0.18, 0.008, 6, 64), brass, body);
        ring.rotation.x = Math.PI / 2;
        ring.position.y = y;
      }

      const nc = document.createElement('canvas');
      nc.width = 128;
      nc.height = 128;
      const nctx = nc.getContext('2d');
      nctx.fillStyle = this.colors[i];
      nctx.beginPath();
      nctx.arc(64, 64, 58, 0, Math.PI * 2);
      nctx.fill();
      nctx.strokeStyle = '#eed3a0';
      nctx.lineWidth = 5;
      nctx.stroke();
      nctx.fillStyle = '#fff8e8';
      nctx.font = 'bold 76px Georgia';
      nctx.textAlign = 'center';
      nctx.textBaseline = 'middle';
      nctx.fillText(i + 1, 64, 68);
      const nt = new THREE.CanvasTexture(nc);
      nt.colorSpace = THREE.SRGBColorSpace;
      const badge = this.mesh(
        new THREE.CircleGeometry(0.135, 32),
        new THREE.MeshStandardMaterial({ map: nt, roughness: 0.4, metalness: 0.1 }),
        body
      );
      badge.position.set(0, 0.59, 0.321);
      badge.rotation.x = -0.15;

      const sc = document.createElement('canvas');
      sc.width = sc.height = 64;
      const sctx = sc.getContext('2d');
      const grad = sctx.createRadialGradient(32, 32, 4, 32, 32, 32);
      grad.addColorStop(0, 'rgba(0,0,0,0.5)');
      grad.addColorStop(0.6, 'rgba(0,0,0,0.28)');
      grad.addColorStop(1, 'transparent');
      sctx.fillStyle = grad;
      sctx.fillRect(0, 0, 64, 64);
      const shadow = new THREE.Mesh(
        new THREE.PlaneGeometry(1.5, 1.5),
        new THREE.MeshBasicMaterial({ map: new THREE.CanvasTexture(sc), transparent: true, depthWrite: false })
      );
      shadow.rotation.x = -Math.PI / 2;
      shadow.position.copy(home);
      shadow.position.y = 0.008;
      this.scene.add(shadow);

      const cue = new THREE.Mesh(
        new THREE.RingGeometry(0.60, 0.64, 48),
        new THREE.MeshBasicMaterial({ color: this.colors[i], transparent: true, opacity: 0, side: THREE.DoubleSide, depthWrite: false })
      );
      cue.rotation.x = -Math.PI / 2;
      cue.position.copy(home);
      cue.position.y = 0.013;
      this.scene.add(cue);

      this.bells.push({
        group, body, home, clapper, shadow, cue,
        held: false, hand: -1, lift: 0, tilt: 0, energy: 0, dx: 0, dy: 0, pulseUntil: 0
      });
    }
  }

  setBellAppearance(styleKey) {
    const style = MATERIAL_STYLES[styleKey] || MATERIAL_STYLES.brass;
    if (!this.bellMaterial) return;
    this.bellMaterial.color.set(style.color);
    this.bellMaterial.metalness = style.metalness;
    this.bellMaterial.roughness = style.roughness;
    this.bellMaterial.clearcoat = style.clearcoat;
    this.bellMaterial.transparent = style.transparent;
    this.bellMaterial.opacity = style.opacity;
    this.bellMaterial.emissive.set(style.emissive);
    this.bellMaterial.emissiveIntensity = style.emissiveIntensity;
    this.bellMaterial.needsUpdate = true;
    if (this.trimBrassMaterial) {
      this.trimBrassMaterial.color.set(styleKey === 'sleigh_silver' ? '#cfd8e3' : styleKey === 'crystal' ? '#bcd4e0' : '#bb984e');
    }
    this.wake();
  }

  /** Shows the first 8, 12 or 16 bells and puts them in rows of four */
  setBellCount(count) {
    const validCount = count === 16 ? 16 : count === 12 ? 12 : 8;
    if (this.bellCount === validCount) return;
    this.bellCount = validCount;
    const rows = Math.ceil(validCount / 4);
    const spacing = rows === 2 ? 2.63 : rows === 3 ? 1.85 : 1.53;
    const scale = rows === 2 ? 1 : rows === 3 ? 0.80 : 0.68;

    this.bells.forEach((bell, n) => {
      const visible = n < validCount;
      bell.group.visible = bell.shadow.visible = bell.cue.visible = visible;
      this.buttons[n].hidden = !visible;
      if (!visible) return;
      const row = Math.floor(n / 4);
      const columns = Math.min(4, validCount - row * 4);
      bell.home.set((n % 4 - (columns - 1) / 2) * 1.95, 0, ((rows - 1) / 2 - row) * spacing);
      bell.group.position.copy(bell.home);
      bell.group.scale.setScalar(scale);
      bell.shadow.position.set(bell.home.x, 0.008, bell.home.z);
      bell.cue.position.set(bell.home.x, 0.013, bell.home.z);
      bell.shadow.scale.setScalar(scale);
      bell.cue.scale.setScalar(scale);
    });
    this.updateCamera();
  }

  async loadEnvironment() {
    try {
      const hdr = await new RGBELoader().loadAsync('./textures/studio.hdr');
      hdr.mapping = THREE.EquirectangularReflectionMapping;
      const pmrem = new THREE.PMREMGenerator(this.renderer);
      const target = pmrem.fromEquirectangular(hdr);
      this.scene.environment = target.texture;
      this.scene.environmentIntensity = 0.85;
      this.environmentTarget = target;
      hdr.dispose();
      pmrem.dispose();
      this.onStatus('3D Studio Ready');
      this.wake();
    } catch {
      this.onStatus('3D Basic Lighting');
    }
  }

  async loadHands() {
    const loader = new GLTFLoader();
    for (let side = 0; side < 2; side++) {
      try {
        const gltf = await loader.loadAsync(`./textures/hand-${side === 0 ? 'left' : 'right'}.glb`);
        const root = new THREE.Group();
        const model = gltf.scene;
        const material = new THREE.MeshPhysicalMaterial({
          color: '#b97958', roughness: 0.62, metalness: 0, clearcoat: 0.04,
          sheen: 0.18, sheenColor: new THREE.Color('#de8b72')
        });
        model.traverse(o => {
          if (o.isMesh) {
            o.material = material;
            o.castShadow = true;
            o.receiveShadow = true;
            o.frustumCulled = false;
          }
        });
        model.rotation.x = Math.PI / 2;
        model.scale.setScalar(5.3);
        model.position.set(0, 1.54, 0.17);
        root.add(model);
        this.scene.add(root);

        const rest = new Map();
        model.traverse(o => {
          if (o.isBone) rest.set(o.name, { bone: o, p: o.position.clone(), q: o.quaternion.clone() });
        });

        const sleeveMat = this.material('#294137', 0.92);
        const sleeve = this.mesh(new THREE.CylinderGeometry(0.19, 0.28, 1, 24), sleeveMat);
        sleeve.frustumCulled = false;

        const cuff = this.mesh(new THREE.CylinderGeometry(0.196, 0.196, 0.15, 24), this.material('#dfd6c3', 0.95), root);
        cuff.rotation.x = Math.PI / 2;
        cuff.position.set(side === 0 ? -0.19 : 0.2, 1.48, 0.48);

        const home = new THREE.Vector3(side === 0 ? -2.3 : 2.3, -0.5, 4.0);
        root.position.copy(home);
        root.rotation.y = side === 0 ? -0.18 : 0.18;
        this.hands[side] = { root, model, rest, home, sleeve, target: -1, grip: 0 };
        this.wake();
      } catch {
        this.onStatus('Hand Model Unavailable');
      }
    }
  }

  poseHand(hand, grip) {
    const sign = hand === this.hands[0] ? 1 : -1;
    for (const finger of ['index', 'middle', 'ring', 'pinky']) {
      const chain = ['phalanx-proximal', 'phalanx-intermediate', 'phalanx-distal', 'tip']
        .map(p => hand.rest.get(`${finger}-finger-${p}`));
      if (chain.some(x => !x)) continue;
      const point = chain[0].p.clone();
      chain.forEach((r, i) => {
        const angle = grip * sign * [0.65, 1.6, 2.15, 2.2][i];
        const q = new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 0, 1), angle);
        r.bone.position.copy(point);
        r.bone.quaternion.copy(q).multiply(r.q);
        if (i < 3) {
          const next = chain[i + 1].p.clone().sub(r.p).applyQuaternion(q);
          point.add(next);
        }
      });
    }
    const thumb = hand.rest.get('thumb-phalanx-distal');
    if (thumb) {
      const q = new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 1, 0), sign * grip * 0.45);
      thumb.bone.quaternion.copy(q).multiply(thumb.q);
    }
  }

  grab(n, hand) {
    const b = this.bells[n];
    if (!b) return;
    b.held = true;
    b.hand = hand;
    if (this.hands[hand]) this.hands[hand].target = n;
    this.wake();
  }

  move(n, dx, dy, vx) {
    const b = this.bells[n];
    if (!b) return;
    b.dx = clamp(dx / 180, -0.5, 0.5);
    b.dy = clamp(dy / 180, -0.4, 0.4);
    b.tilt = clamp(vx * 0.025, -0.65, 0.65);
    this.wake();
  }

  release(n, hand) {
    const b = this.bells[n];
    if (!b) return;
    b.held = false;
    b.dx = 0;
    b.dy = 0;
    if (this.hands[hand] && this.hands[hand].target === n) this.hands[hand].target = -1;
    b.hand = -1;
    this.wake();
  }

  strike(n, strength = 0.8) {
    const b = this.bells[n];
    if (!b || !b.group.visible) return;
    b.energy = Math.min(1.5, b.energy + 0.72 * strength);
    const side = (n % 4) < 2 ? 0 : 1;
    this.sideLastBell[side] = n;
    const hand = this.hands[side];
    if (hand && !b.held) {
      hand.target = n;
      b.pulseHand = side;
      b.pulseUntil = performance.now() + 560;
    }
    const light = this.strikeLights[this.nextLight++ % this.strikeLights.length];
    light.position.copy(b.group.position);
    light.position.y += 1.25;
    light.color.set(this.colors[n]).lerp(new THREE.Color('#ffd9a3'), 0.66);
    light.intensity = 6.5 * strength;
    this.wake();
  }

  // Called at 60Hz from DSP telemetry so MIDI, Mod Wheel, and Poly AT animate the 3D hands & bells!
  syncFromDSP(bellsState) {
    if (!bellsState || !this.bells.length) return;
    let woke = false;
    const now = performance.now();

    for (let i = 0; i < Math.min(this.bellCount, bellsState.length); i++) {
      const ds = bellsState[i];
      const b = this.bells[i];
      if (!b) continue;

      if (ds.strikes > this.dspStrikes[i]) {
        this.dspStrikes[i] = ds.strikes;
        this.strike(i, Math.max(0.3, ds.vel || 0.75));
        woke = true;
      }

      const midiHeld = !!ds.held;
      this.dspHeld[i] = midiHeld;
      this.dspEnergy[i] = ds.energy || 0;

      if (midiHeld || ds.energy > 0.05) {
        b.cue.material.opacity = 0.82;
        if (ds.energy > 0.05) {
          b.energy = Math.max(b.energy, Math.min(1.45, ds.energy));
        }
        if (midiHeld && !b.held) {
          const side = (i % 4) < 2 ? 0 : 1;
          if (this.hands[side]) this.hands[side].target = i;
          b.pulseUntil = now + 220;
        }
        woke = true;
      } else {
        b.cue.material.opacity = 0;
      }
    }

    if (woke) this.wake();
  }

  setLighting(mode) {
    this.targetLighting = mode === 1 ? 1 : 0;
    this.wake();
  }

  updateLighting(dt) {
    const changing = Math.abs(this.lighting - this.targetLighting) > 0.002;
    if (changing) {
      this.lighting = lerp(this.lighting, this.targetLighting, 1 - Math.exp(-dt * 5));
      const t = this.lighting;
      this.sun.intensity = lerp(2.4, 0.48, t);
      this.sun.color.set('#fff0d5').lerp(new THREE.Color('#afc6ff'), t);
      this.fill.intensity = lerp(0.65, 0.3, t);
      this.ambient.intensity = lerp(0.75, 0.44, t);
      this.scene.environmentIntensity = lerp(0.85, 0.53, t);
      this.lamp.intensity = lerp(12, 66, t);
      this.shade.emissiveIntensity = lerp(0.35, 1.05, t);
      this.windowGlow.color.set('#cbdbe2').lerp(new THREE.Color('#465671'), t);
    }
    let glowing = false;
    for (const light of this.strikeLights) {
      if (light.intensity > 0.03) {
        light.intensity *= Math.exp(-dt * 8);
        glowing = true;
      } else {
        light.intensity = 0;
      }
    }
    return changing || glowing;
  }

  resize() {
    const w = this.stage.clientWidth;
    const h = this.stage.clientHeight;
    if (!w || !h) return;
    this.renderer.setSize(w, h, false);
    this.camera.aspect = w / h;
    this.updateCamera();
  }

  orbit(dx, dy) {
    this.view.yaw = clamp(this.view.yaw + dx, -1.15, 1.15);
    this.view.tilt = clamp(this.view.tilt + dy, 0.53, 1.05);
    this.updateCamera();
  }

  zoom(factor) {
    this.view.zoom = clamp(this.view.zoom * factor, 0.76, 1.25);
    this.updateCamera();
  }

  resetView() {
    this.view = { yaw: 0, tilt: 0.71, zoom: 1 };
    this.updateCamera();
  }

  updateCamera() {
    const { yaw, zoom } = this.view;
    const aspect = this.camera.aspect || 1.6;
    const tilt = clamp(this.view.tilt + Math.max(0, Math.ceil(this.bellCount / 4) - 2) * 0.13, 0.53, 1.20);
    this.camera.fov = clamp((2 * Math.atan(Math.tan(0.39) / aspect) * 180) / Math.PI, 39, 88);
    const distance = 10.65 / zoom;
    const flat = distance * Math.cos(tilt);
    this.camera.position.set(flat * Math.sin(yaw), 0.45 + distance * Math.sin(tilt), flat * Math.cos(yaw));
    this.camera.lookAt(0, 0.45, 0);
    this.camera.updateProjectionMatrix();
    this.sideWalls[0].visible = this.camera.position.x > -6.6;
    this.sideWalls[1].visible = this.camera.position.x < 6.6;
    this.layoutButtons();
    this.wake();
  }

  layoutButtons() {
    this.camera.updateMatrixWorld();
    const w = this.stage.clientWidth;
    const h = this.stage.clientHeight;
    if (!w || !h) return;
    for (let i = 0; i < this.bellCount; i++) {
      const { home, group } = this.bells[i];
      const points = [];
      const scale = group.scale.x;
      for (const [height, radius] of [[0.025, 0.58], [0.3, 0.46], [1, 0.19], [1.92, 0.14]]) {
        for (let angle = 0; angle < 8; angle++) {
          const theta = (angle * Math.PI) / 4;
          points.push(
            new THREE.Vector3(home.x + scale * radius * Math.cos(theta), scale * height, home.z + scale * radius * Math.sin(theta))
              .project(this.camera)
          );
        }
      }
      const xs = points.map(p => (p.x * 0.5 + 0.5) * w);
      const ys = points.map(p => (0.5 - p.y * 0.5) * h);
      const x0 = Math.min(...xs);
      const x1 = Math.max(...xs);
      const y0 = Math.min(...ys);
      const y1 = Math.max(...ys);
      const width = Math.max(44, x1 - x0 + 10);
      Object.assign(this.buttons[i].style, {
        left: `${(x0 + x1 - width) / 2}px`,
        top: `${y0 - 4}px`,
        width: `${width}px`,
        height: `${Math.max(52, y1 - y0 + 24)}px`,
        zIndex: String(Math.round(100 - this.camera.position.distanceTo(home) * 4))
      });
    }
  }

  /** Nothing is drawn while another page is open */
  setVisible(visible) {
    this.active = visible;
    if (visible) this.wake();
  }

  /** Half the frames, one pixel per point and no shadows */
  setLowPower(on) {
    if (on === !!this.lowPower) return;
    this.lowPower = on;
    this.renderer.setPixelRatio(on ? 1 : Math.min(window.devicePixelRatio || 1, 2));
    this.renderer.shadowMap.enabled = !on;
    this.scene.traverse(o => {
      for (const m of [o.material].flat()) if (m) m.needsUpdate = true;
    });
    this.resize();
  }

  wake() {
    this.dirty = this.lowPower ? 20 : 90;
    if (this.active && !this.frame && !this.contextLost) {
      this.frame = requestAnimationFrame(t => this.animate(t));
    }
  }

  animate(now) {
    this.frame = 0;
    if (!this.active || this.contextLost) return;
    if (this.lowPower && this.last && now - this.last < 32) {
      this.frame = requestAnimationFrame(t => this.animate(t));
      return;
    }
    const dt = Math.min(0.05, (now - (this.last || now)) / 1000);
    this.last = now;
    const a = 1 - Math.exp(-dt * 14);
    let moving = this.updateLighting(dt);

    for (let idx = 0; idx < this.bells.length; idx++) {
      const b = this.bells[idx];
      if (!b.group.visible) continue;
      const midiActive = this.dspHeld[idx] || this.dspEnergy[idx] > 0.05;
      const pulse = b.pulseUntil > now;
      if (!pulse && !midiActive && b.pulseHand !== undefined) {
        const hand = this.hands[b.pulseHand];
        if (hand?.target === idx && !b.held) hand.target = -1;
        b.pulseHand = undefined;
      }

      const targetLift = b.held ? 0.68 : (midiActive ? 0.56 : (pulse ? 0.38 : 0));
      b.lift = lerp(b.lift, targetLift, a);
      b.energy *= Math.exp(-dt * 5.2);
      b.tilt *= Math.exp(-dt * 8);

      b.group.position.set(b.home.x + b.dx, b.home.y + b.lift, b.home.z + b.dy);
      const wobble = Math.sin(now * 0.032 + idx * 0.9) * b.energy * 0.28;
      b.body.rotation.z = wobble + b.tilt;
      b.body.rotation.x = Math.cos(now * 0.024 + idx) * b.energy * 0.08;
      b.body.position.set(Math.sin(b.body.rotation.z) * 1.43, (1 - Math.cos(b.body.rotation.z)) * 1.43, 0);
      b.clapper.rotation.z = -b.body.rotation.z * 1.9;
      b.shadow.material.opacity = 1 - b.lift * 0.7;

      if (b.energy > 0.006 || Math.abs(b.lift - targetLift) > 0.001 || b.held || midiActive) {
        moving = true;
      }
    }

    for (let i = 0; i < 2; i++) {
      const hand = this.hands[i];
      if (!hand) continue;

      // Release target if its bell is no longer held/pulsing
      if (hand.target >= 0) {
        const tb = this.bells[hand.target];
        const tActive = tb && (tb.held || tb.pulseUntil > now || this.dspHeld[hand.target] || this.dspEnergy[hand.target] > 0.05);
        if (!tActive) hand.target = -1;
      }

      const target = hand.target >= 0 ? this.bells[hand.target] : null;
      const position = target
        ? target.group.position.clone().addScaledVector(target.body.position, target.group.scale.x)
        : hand.home;
      if (target) position.y += 1.43 * (target.group.scale.x - 1);

      hand.root.position.lerp(position, a);
      hand.grip = lerp(hand.grip, target ? 1 : 0, a);
      this.poseHand(hand, hand.grip);
      hand.root.rotation.z = target ? target.body.rotation.z : 0;
      hand.root.updateMatrixWorld();

      const wrist = hand.root.localToWorld(new THREE.Vector3(i === 0 ? -0.19 : 0.2, 1.48, 0.53));
      const shoulder = new THREE.Vector3(i === 0 ? -2.7 : 2.7, 0.4, 7.2);
      const arm = shoulder.clone().sub(wrist);
      hand.sleeve.position.copy(wrist).addScaledVector(arm, 0.5);
      hand.sleeve.scale.y = arm.length();
      hand.sleeve.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), arm.normalize());

      if (hand.root.position.distanceTo(position) > 0.005) moving = true;
    }

    this.renderer.render(this.scene, this.camera);
    this.dirty--;
    if (moving || this.dirty > 0) {
      this.frame = requestAnimationFrame(t => this.animate(t));
    } else {
      this.last = 0;
    }
  }
}
