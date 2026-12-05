<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { isValidAddress } from "../format";
  import Icon from "./Icon.svelte";

  const target = launcher.dialog;
  const editing = target?.mode === "edit" ? launcher.settings.servers.find((s) => s.id === target.id) : undefined;

  let name = $state(editing?.name ?? "");
  let address = $state(editing?.address ?? "");
  let touched = $state(false);
  let confirmRemove = $state(false);
  let nameInput: HTMLInputElement | undefined = $state();

  $effect(() => {
    nameInput?.focus();
  });

  const addressOk = $derived(isValidAddress(address));
  const canSave = $derived(name.trim().length > 0 && addressOk);

  function submit(event: SubmitEvent) {
    event.preventDefault();
    touched = true;
    if (canSave) {
      void launcher.upsertServer({ id: editing?.id, name, address });
    }
  }

  function close() {
    launcher.dialog = null;
  }
</script>

<svelte:window onkeydown={(event) => event.key === "Escape" && close()} />

<div class="scrim" role="presentation" onclick={(event) => event.target === event.currentTarget && close()}>
  <form class="dialog panel paper" onsubmit={submit} aria-labelledby="dialog-title">
    <header>
      <div>
        <span class="label">{editing ? "Edit server" : "New server"}</span>
        <h2 id="dialog-title" class="gothic">{editing ? editing.name : "Where does your crew play?"}</h2>
      </div>
      <button type="button" class="btn bare icon" aria-label="Close" onclick={close}>
        <Icon name="close" size={18} />
      </button>
    </header>

    <label class="field">
      <span class="label">Name</span>
      <input class="input" bind:this={nameInput} bind:value={name} maxlength="40" placeholder="Grove Street crew" />
    </label>

    <label class="field">
      <span class="label">Address</span>
      <input
        class="input cond"
        class:invalid={touched && !addressOk}
        bind:value={address}
        maxlength="80"
        spellcheck="false"
        placeholder="192.168.1.20:6767"
        onblur={() => (touched = true)}
      />
      <span class="hint" class:bad={touched && !addressOk}>
        {touched && !addressOk
          ? "Use host:port, for example 192.168.1.20:6767"
          : "IP or hostname. Port 6767 if you leave it out."}
      </span>
    </label>

    <footer>
      {#if editing}
        {#if confirmRemove}
          <button type="button" class="btn danger" onclick={() => launcher.removeServer(editing.id)}>
            <Icon name="trash" size={15} /> Remove for good
          </button>
        {:else}
          <button type="button" class="btn bare danger" onclick={() => (confirmRemove = true)}>
            <Icon name="trash" size={15} /> Remove
          </button>
        {/if}
      {/if}
      <span class="grow"></span>
      <button type="button" class="btn bare" onclick={close}>Cancel</button>
      <button type="submit" class="btn solid" disabled={!canSave}>{editing ? "Save" : "Add server"}</button>
    </footer>
  </form>
</div>

<style>
  .scrim {
    position: fixed;
    inset: 40px 0 0;
    z-index: 30;
    display: grid;
    place-items: center;
    background: rgba(22, 19, 16, 0.55);
    animation: show 160ms var(--ease) both;
  }

  .dialog {
    display: grid;
    gap: 16px;
    width: 460px;
    padding: 20px 22px 18px;
    border: 2px solid var(--ink);
    animation: enter 200ms var(--ease) both;
  }

  @keyframes show {
    from {
      opacity: 0;
    }
  }

  header {
    display: flex;
    align-items: flex-start;
    justify-content: space-between;
    gap: 12px;
  }

  h2 {
    margin-top: 4px;
    font-size: 34px;
    overflow-wrap: anywhere;
  }

  footer {
    display: flex;
    align-items: center;
    gap: 8px;
    padding-top: 4px;
  }

  .grow {
    flex: 1;
  }
</style>
