<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";
  import Welcome from "./Welcome.svelte";

  const SLIDE_MS = 8000;

  let hovering = $state(false);

  const count = $derived(launcher.art.length);
  const still = $derived(
    count < 2 ||
      hovering ||
      launcher.settings.reducedEffects ||
      launcher.launching ||
      launcher.settingsOpen ||
      launcher.dialog !== null,
  );

  $effect(() => {
    const index = launcher.artIndex;
    if (still) {
      return;
    }
    const timer = setTimeout(() => void launcher.showArt(index + 1), SLIDE_MS);
    return () => clearTimeout(timer);
  });
</script>

{#if count > 0}
  <figure
    class="art panel deep"
    aria-label="San Andreas artwork from your game"
    onmouseenter={() => (hovering = true)}
    onmouseleave={() => (hovering = false)}
  >
    {#each launcher.art as image, index (image.url)}
      <img src={image.url} alt="" draggable="false" class:active={index === launcher.artIndex} />
    {/each}
    {#if count > 1}
      <button class="step prev" aria-label="Previous artwork" onclick={() => launcher.showArt(launcher.artIndex - 1)}>
        <Icon name="left" size={18} />
      </button>
      <button class="step next" aria-label="Next artwork" onclick={() => launcher.showArt(launcher.artIndex + 1)}>
        <Icon name="right" size={18} />
      </button>
      <nav class="tabs" aria-label="Artwork">
        {#each launcher.art as image, index (image.url)}
          <button
            class:on={index === launcher.artIndex}
            aria-label="Artwork {index + 1}"
            onclick={() => launcher.showArt(index)}
          ></button>
        {/each}
      </nav>
    {/if}
  </figure>
{:else}
  <Welcome />
{/if}

<style>
  .art {
    grid-area: art;
    margin: 0;
  }

  img {
    position: absolute;
    inset: 0;
    width: 100%;
    height: 100%;
    object-fit: cover;
    opacity: 0;
    transition: opacity 900ms var(--ease);
  }

  img.active {
    opacity: 1;
  }

  .step {
    position: absolute;
    top: 50%;
    display: grid;
    place-items: center;
    width: 34px;
    height: 34px;
    margin-top: -17px;
    background: var(--paper);
    color: var(--ink);
    opacity: 0;
    transition:
      opacity 160ms var(--ease),
      background 120ms var(--ease);
  }

  .step:hover {
    background: var(--ink);
    color: var(--paper);
  }

  .prev {
    left: 0;
  }

  .next {
    right: 0;
  }

  .art:hover .step,
  .step:focus-visible {
    opacity: 1;
  }

  .tabs {
    position: absolute;
    left: 0;
    bottom: 0;
    display: flex;
    gap: 6px;
    padding: 8px 10px 0 0;
    background: var(--paper);
  }

  .tabs button {
    width: 12px;
    height: 12px;
    border: 2px solid var(--ink);
    transition: background 160ms var(--ease);
  }

  .tabs button.on,
  .tabs button:hover {
    background: var(--ink);
  }
</style>
