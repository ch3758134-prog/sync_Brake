/** A1 仅描述界面所需数据，不定义 MCU 线协议或参数范围。 */
export interface BrakeConfigView {
  readonly weightLabel: string
  readonly level: number
  readonly min: number
  readonly max: number
}
export type DeviceView =
  | { readonly kind: 'disconnected' }
  | { readonly kind: 'synchronizing' }
  | { readonly kind: 'ready'; readonly config: BrakeConfigView; readonly statusLabel: string }
  | { readonly kind: 'stale' }

export function visibleConfig(view: DeviceView): BrakeConfigView | null {
  return view.kind === 'ready' ? view.config : null
}
