<script lang="ts">
  let { still = false }: { still?: boolean } = $props();
</script>

<div class="backdrop" class:still aria-hidden="true">
  <div class="halo"></div>
  <div class="sun"></div>
  <div class="floor"><div class="plane"></div></div>
  <div class="haze"></div>
  <div class="grain"></div>
</div>

<style>
  .backdrop {
    position: absolute;
    inset: 0;
    overflow: hidden;
    pointer-events: none;
    contain: strict;
  }

  .halo {
    position: absolute;
    inset: 0;
    background:
      radial-gradient(60% 55% at 78% 78%, rgba(255, 106, 61, 0.3), transparent 70%),
      radial-gradient(45% 50% at 95% 40%, rgba(123, 63, 228, 0.22), transparent 70%),
      radial-gradient(40% 40% at 10% 0%, rgba(232, 51, 111, 0.08), transparent 70%);
  }

  .sun {
    position: absolute;
    width: 340px;
    height: 340px;
    right: -70px;
    bottom: 26%;
    transform: translateY(50%);
    border-radius: 50%;
    background: linear-gradient(180deg, #ffd27a 0%, #ff8a3d 38%, #ff4f63 66%, #a43be0 100%);
    opacity: 0.6;
    mask-image: linear-gradient(
      180deg,
      #000 0 52%,
      transparent 52% 55%,
      #000 55% 62%,
      transparent 62% 66.5%,
      #000 66.5% 72%,
      transparent 72% 77.5%,
      #000 77.5% 81.5%,
      transparent 81.5% 88%,
      #000 88% 91%,
      transparent 91%
    );
  }

  .floor {
    position: absolute;
    left: -20%;
    right: -20%;
    bottom: 0;
    height: 26%;
    perspective: 260px;
    perspective-origin: 70% 0%;
    mask-image: linear-gradient(to top, #000 10%, transparent 92%);
    background: linear-gradient(to top, rgba(9, 8, 13, 0.2), rgba(9, 8, 13, 0.85));
  }

  .plane {
    position: absolute;
    inset: -100% 0 0;
    transform-origin: 50% 100%;
    transform: rotateX(74deg);
    background:
      linear-gradient(rgba(255, 106, 61, 0.55) 1.5px, transparent 1.5px) 0 0 / 72px 72px,
      linear-gradient(90deg, rgba(232, 51, 111, 0.4) 1.5px, transparent 1.5px) 0 0 / 72px 72px;
    animation: drive 6s linear infinite;
    will-change: transform;
  }

  @keyframes drive {
    from {
      transform: rotateX(74deg) translateY(0);
    }
    to {
      transform: rotateX(74deg) translateY(72px);
    }
  }

  .haze {
    position: absolute;
    left: 0;
    right: 0;
    bottom: 26%;
    height: 1px;
    background: linear-gradient(90deg, transparent, rgba(255, 138, 61, 0.7) 60%, rgba(164, 59, 224, 0.6), transparent);
    box-shadow: 0 0 24px 6px rgba(255, 106, 61, 0.25);
  }

  .still .plane {
    animation: none;
  }

  .grain {
    position: absolute;
    inset: 0;
    opacity: 0.08;
    background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='160' height='160'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='2' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)'/%3E%3C/svg%3E");
  }
</style>
