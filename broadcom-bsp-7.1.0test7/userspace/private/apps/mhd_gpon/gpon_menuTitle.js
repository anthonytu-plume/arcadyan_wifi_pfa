
MENU_GPON_MGMT               = 0
MENU_OMCI_CFG                = 1
MENU_OMCI_GET_SET            = 2
MENU_OMCI_CREATE             = 3
MENU_OMCI_GET_NEXT           = 4
MENU_OMCI_DOWNLOAD           = 5
MENU_OMCI_SYSTEM             = 6

var menuTitle = new Array();
menuTitle[MENU_GPON_MGMT]                             = 'GPON Management';
menuTitle[MENU_OMCI_CFG]                              = 'OMCI Configuration';
menuTitle[MENU_OMCI_GET_SET]                          = 'Get/Set/Reboot';
menuTitle[MENU_OMCI_CREATE]                           = 'Create';
menuTitle[MENU_OMCI_GET_NEXT]                         = 'Get Next';
menuTitle[MENU_OMCI_DOWNLOAD]                         = 'Download';
menuTitle[MENU_OMCI_SYSTEM]                           = 'System';

function getMenuTitle(index) {
   return menuTitle[index];
}
