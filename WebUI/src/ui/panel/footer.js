/**
 * NEURONiK — pie del panel: texto de estado + código JSON que el host lee.
 */

export function buildFooter(ctx) {
  const footer = document.createElement('footer');
  footer.className = 'panel-footer';

  const footerText = document.createElement('span');
  const footerState = document.createElement('code');

  footer.append(footerText, footerState);

  ctx.footerText = footerText;
  ctx.footerState = footerState;

  return footer;
}
