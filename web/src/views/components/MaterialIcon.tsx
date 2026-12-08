// Componente de ícones Material Symbols Rounded (SVG local, herda a cor do texto).
import addSvg from '@material-symbols/svg-400/rounded/add.svg?raw'
import arrowBackSvg from '@material-symbols/svg-400/rounded/arrow_back.svg?raw'
import arrowDownwardSvg from '@material-symbols/svg-400/rounded/arrow_downward.svg?raw'
import arrowUpwardSvg from '@material-symbols/svg-400/rounded/arrow_upward.svg?raw'
import assignmentSvg from '@material-symbols/svg-400/rounded/assignment.svg?raw'
import backspaceSvg from '@material-symbols/svg-400/rounded/backspace.svg?raw'
import barChartSvg from '@material-symbols/svg-400/rounded/bar_chart.svg?raw'
import barcodeScannerSvg from '@material-symbols/svg-400/rounded/barcode_scanner.svg?raw'
import checkCircleSvg from '@material-symbols/svg-400/rounded/check_circle.svg?raw'
import closeSvg from '@material-symbols/svg-400/rounded/close.svg?raw'
import contactlessSvg from '@material-symbols/svg-400/rounded/contactless.svg?raw'
import contentCopySvg from '@material-symbols/svg-400/rounded/content_copy.svg?raw'
import creditCardSvg from '@material-symbols/svg-400/rounded/credit_card.svg?raw'
import deleteSvg from '@material-symbols/svg-400/rounded/delete.svg?raw'
import editSvg from '@material-symbols/svg-400/rounded/edit.svg?raw'
import errorSvg from '@material-symbols/svg-400/rounded/error.svg?raw'
import filterAltSvg from '@material-symbols/svg-400/rounded/filter_alt.svg?raw'
import historySvg from '@material-symbols/svg-400/rounded/history.svg?raw'
import infoSvg from '@material-symbols/svg-400/rounded/info.svg?raw'
import inventory2Svg from '@material-symbols/svg-400/rounded/inventory_2.svg?raw'
import notificationsActiveSvg from '@material-symbols/svg-400/rounded/notifications_active.svg?raw'
import paymentsSvg from '@material-symbols/svg-400/rounded/payments.svg?raw'
import qrCodeScannerSvg from '@material-symbols/svg-400/rounded/qr_code_scanner.svg?raw'
import receiptLongSvg from '@material-symbols/svg-400/rounded/receipt_long.svg?raw'
import refreshSvg from '@material-symbols/svg-400/rounded/refresh.svg?raw'
import removeSvg from '@material-symbols/svg-400/rounded/remove.svg?raw'
import searchSvg from '@material-symbols/svg-400/rounded/search.svg?raw'
import shoppingCartSvg from '@material-symbols/svg-400/rounded/shopping_cart.svg?raw'
import storeSvg from '@material-symbols/svg-400/rounded/store.svg?raw'
import verifiedUserSvg from '@material-symbols/svg-400/rounded/verified_user.svg?raw'
import warningSvg from '@material-symbols/svg-400/rounded/warning.svg?raw'

const ICONS = {
  add: addSvg,
  arrow_back: arrowBackSvg,
  arrow_downward: arrowDownwardSvg,
  arrow_upward: arrowUpwardSvg,
  assignment: assignmentSvg,
  backspace: backspaceSvg,
  bar_chart: barChartSvg,
  barcode_scanner: barcodeScannerSvg,
  check_circle: checkCircleSvg,
  close: closeSvg,
  contactless: contactlessSvg,
  content_copy: contentCopySvg,
  credit_card: creditCardSvg,
  delete: deleteSvg,
  edit: editSvg,
  error: errorSvg,
  filter_alt: filterAltSvg,
  history: historySvg,
  info: infoSvg,
  inventory_2: inventory2Svg,
  notifications_active: notificationsActiveSvg,
  payments: paymentsSvg,
  qr_code_scanner: qrCodeScannerSvg,
  receipt_long: receiptLongSvg,
  refresh: refreshSvg,
  remove: removeSvg,
  search: searchSvg,
  shopping_cart: shoppingCartSvg,
  store: storeSvg,
  verified_user: verifiedUserSvg,
  warning: warningSvg,
} as const

export type MaterialIconName = keyof typeof ICONS

export function MaterialIcon({
  name,
  size = 20,
  className,
}: {
  name: MaterialIconName
  size?: number
  className?: string
}) {
  const markup = ICONS[name].replace(
    '<svg ',
    `<svg width="${size}" height="${size}" fill="currentColor" aria-hidden="true" style="display:block;flex-shrink:0" `,
  )
  return (
    <span
      className={className ? `material-icon ${className}` : 'material-icon'}
      style={{ display: 'inline-flex', alignItems: 'center', lineHeight: 0 }}
      aria-hidden="true"
      dangerouslySetInnerHTML={{ __html: markup }}
    />
  )
}
