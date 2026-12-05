<script lang="ts">
  type Name =
    | "gear"
    | "minus"
    | "close"
    | "plus"
    | "refresh"
    | "star"
    | "play"
    | "users"
    | "crown"
    | "disk"
    | "clock"
    | "folder"
    | "key"
    | "check"
    | "alert"
    | "external"
    | "copy"
    | "trash"
    | "pencil"
    | "user"
    | "globe"
    | "left"
    | "right"
    | "lock"
    | "eye"
    | "eyeOff";

  let { name, size = 16, filled = false }: { name: Name; size?: number; filled?: boolean } = $props();

  const paths: Record<Name, string> = {
    gear: "M12 15.2a3.2 3.2 0 1 0 0-6.4 3.2 3.2 0 0 0 0 6.4Z M19.4 13.5l1.6 1.2-2 3.4-1.9-.7a7.6 7.6 0 0 1-1.8 1l-.3 2h-4l-.3-2a7.6 7.6 0 0 1-1.8-1l-1.9.7-2-3.4 1.6-1.2a7.4 7.4 0 0 1 0-3L3 9.3l2-3.4 1.9.7a7.6 7.6 0 0 1 1.8-1l.3-2h4l.3 2a7.6 7.6 0 0 1 1.8 1l1.9-.7 2 3.4-1.6 1.2a7.4 7.4 0 0 1 0 3Z",
    minus: "M5 12h14",
    left: "M15 5l-7 7 7 7",
    right: "M9 5l7 7-7 7",
    lock: "M6 11h12v9H6Z M8.5 11V8a3.5 3.5 0 0 1 7 0v3",
    eye: "M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12Z M12 14.8a2.8 2.8 0 1 0 0-5.6 2.8 2.8 0 0 0 0 5.6Z",
    eyeOff: "M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12Z M4 4l16 16",
    close: "M6 6l12 12M18 6L6 18",
    plus: "M12 5v14M5 12h14",
    refresh: "M20 11a8 8 0 1 0-2.3 5.7M20 5v6h-6",
    star: "M12 3.5l2.6 5.3 5.9.9-4.2 4.1 1 5.8L12 16.9l-5.3 2.7 1-5.8-4.2-4.1 5.9-.9Z",
    play: "M8 5.5v13l10.5-6.5Z",
    users: "M9 11a3.5 3.5 0 1 0 0-7 3.5 3.5 0 0 0 0 7Z M2.5 20a6.5 6.5 0 0 1 13 0 M16 4.3a3.5 3.5 0 0 1 0 6.4 M18 14.2a6.5 6.5 0 0 1 3.5 5.8",
    crown: "M3.5 8l4.3 3.6L12 5l4.2 6.6L20.5 8l-1.8 10H5.3Z",
    disk: "M5 4h11l3 3v13H5Z M8 4v5h7V4 M8 20v-6h8v6",
    clock: "M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18Z M12 7v5l3.2 2",
    folder: "M3.5 6.5a2 2 0 0 1 2-2h4l2 2.5h7a2 2 0 0 1 2 2v8.5a2 2 0 0 1-2 2h-13a2 2 0 0 1-2-2Z",
    key: "M14.5 14a5 5 0 1 0-4.6-3l-6.4 6.4V20h2.6v-1.8h1.8v-1.8h1.8l1.8-1.8A5 5 0 0 0 14.5 14Z M16 8.5h.01",
    check: "M5 12.5l4.2 4.2L19 7",
    alert: "M12 4l9 16H3Z M12 10v4.5 M12 17.5h.01",
    external: "M14 4h6v6 M20 4l-9 9 M18 14v5a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V7a1 1 0 0 1 1-1h5",
    copy: "M9 9h10v11H9Z M5 15V4h10",
    trash: "M4.5 7h15 M9.5 7V4.5h5V7 M6.5 7l1 13h9l1-13",
    pencil: "M4 20l1-4.5L15.5 5a2.1 2.1 0 0 1 3 3L8 18.5Z M13.5 7l3 3",
    user: "M12 12a4 4 0 1 0 0-8 4 4 0 0 0 0 8Z M4.5 20.5a7.5 7.5 0 0 1 15 0",
    globe: "M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18Z M3 12h18 M12 3c2.5 2.7 3.6 5.7 3.6 9s-1.1 6.3-3.6 9c-2.5-2.7-3.6-5.7-3.6-9S9.5 5.7 12 3Z",
  };
</script>

<svg
  width={size}
  height={size}
  viewBox="0 0 24 24"
  fill={filled ? "currentColor" : "none"}
  stroke="currentColor"
  stroke-width="1.8"
  stroke-linecap="round"
  stroke-linejoin="round"
  aria-hidden="true"
>
  <path d={paths[name]} />
</svg>
