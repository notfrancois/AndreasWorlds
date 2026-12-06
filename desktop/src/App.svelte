<script lang="ts">
  import { onMount } from "svelte";
  import { launcher } from "./lib/launcher.svelte";
  import ArtPanel from "./lib/components/ArtPanel.svelte";
  import PlayPanel from "./lib/components/PlayPanel.svelte";
  import ServerDialog from "./lib/components/ServerDialog.svelte";
  import ServerList from "./lib/components/ServerList.svelte";
  import SettingsPanel from "./lib/components/SettingsPanel.svelte";
  import StatsColumn from "./lib/components/StatsColumn.svelte";
  import TitleBar from "./lib/components/TitleBar.svelte";
  import WorldPanel from "./lib/components/WorldPanel.svelte";

  const palette = $derived(launcher.palette);

  onMount(() => {
    void launcher.init();
    return () => launcher.dispose();
  });
</script>

<div
  class="shell"
  class:calm={launcher.settings.reducedEffects}
  style:--tone={palette.tone}
  style:--tone-ink={palette.toneInk}
  style:--mid={palette.mid}
  style:--mid-ink={palette.midInk}
  style:--deep={palette.deep}
  style:--deep-ink={palette.deepInk}
  style:--accent={palette.accent}
  style:--accent-ink={palette.accentInk}
>
  <TitleBar />
  {#if launcher.fatal}
    <div class="state">
      <strong class="gothic">The launcher could not start</strong>
      <p class="cond">{launcher.fatal}</p>
    </div>
  {:else if launcher.booted}
    <main class="grid">
      <ServerList />
      <ArtPanel />
      <StatsColumn />
      <div class="deck">
        <WorldPanel />
        <PlayPanel />
      </div>
    </main>
    {#if launcher.settingsOpen}
      <SettingsPanel />
    {/if}
    {#if launcher.dialog}
      <ServerDialog />
    {/if}
  {:else}
    <div class="state" aria-label="Loading">
      <span class="gothic boot">AndreasWorlds</span>
    </div>
  {/if}
</div>

<style>
  .shell {
    display: flex;
    flex-direction: column;
    height: 100%;
    background: var(--paper);
    transition:
      --tone 900ms var(--ease),
      --tone-ink 900ms var(--ease),
      --mid 900ms var(--ease),
      --mid-ink 900ms var(--ease),
      --deep 900ms var(--ease),
      --deep-ink 900ms var(--ease),
      --accent 900ms var(--ease),
      --accent-ink 900ms var(--ease);
  }

  .shell.calm {
    transition: none;
  }

  .grid {
    flex: 1;
    min-height: 0;
    display: grid;
    grid-template-columns: 300px 608px 160px;
    grid-template-rows: 456px minmax(0, 1fr);
    grid-template-areas:
      "rail art stats"
      "rail deck deck";
    gap: var(--gutter);
    padding: 0 var(--gutter) var(--gutter);
  }

  .deck {
    grid-area: deck;
    display: grid;
    grid-template-columns: minmax(0, 1fr) 300px;
    gap: var(--gutter);
    min-height: 0;
  }

  .state {
    flex: 1;
    display: grid;
    place-content: center;
    justify-items: center;
    gap: 10px;
    text-align: center;
  }

  .state strong {
    font-size: 34px;
  }

  .state p {
    max-width: 520px;
    color: var(--bad);
  }

  .boot {
    font-size: 54px;
    animation: fade 1.4s ease-in-out infinite;
  }
</style>
