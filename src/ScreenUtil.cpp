// Copyright (C) 2010-2026 Michael Wiklund.
// All rights reserved.
// Contact: arnlib@wiklunden.se
//
// This file is part of the ArnLib - Active Registry Network.
// Parts of ArnLib depend on Qt and/or other libraries that have their own
// licenses. Usage of these other libraries is subject to their respective
// license agreements.
//
// GNU General Public License Usage
// This file may be used under the terms of the GNU General Public
// License version 3.0 as published by the Free Software Foundation and appearing
// in the file LICENSE_GPL.txt included in the packaging of this file.
//
// Other Usage
// Alternatively, this file may be used in accordance with the terms and conditions
// contained in a signed written agreement between you and Michael Wiklund.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
// PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more details.
//

#include "ScreenUtil.hpp"
#include "Math.hpp"
#include <QRect>
#include <QList>

#if QT_VERSION >= 0x050000
#  include <QGuiApplication>
#  include <QScreen>
#else
#  include <QApplication>
#  include <QDesktopWidget>
#endif


namespace ScreenUtil
{

static QList<QRect>  availableGeometries( QRect& primary)
{
    QList<QRect>  geoList;
#if QT_VERSION >= 0x050000
    foreach (QScreen* screen, QGuiApplication::screens()) {
        geoList += screen->availableGeometry();
    }
    QScreen*  primScreen = QGuiApplication::primaryScreen();
    primary = primScreen ? primScreen->availableGeometry() : QRect();
#else
    QDesktopWidget*  desktop = QApplication::desktop();
    for (int i = 0; i < desktop->screenCount(); ++i) {
        geoList += desktop->availableGeometry( i);
    }
    primary = desktop->availableGeometry();
#endif
    return geoList;
}


QPoint  visiblePos( const QPoint& pos, const QSize& size)
{
    static const int  titleHeight = 30;  // Approx title bar area
    static const int  minGrabW    = 50;  // Minimum visible part of title bar to be grabbable
    static const int  minGrabH    = 20;

    QRect  primary;
    QList<QRect>  geoList = availableGeometries( primary);
    if (geoList.isEmpty() || !primary.isValid())
        return pos;  // No screen info, leave as is

    QRect  winRect( pos, size);
    QRect  grabRect( pos, QSize( size.width(), titleHeight));
    QRect  bestGeo;
    int    bestArea = 0;
    foreach (const QRect& geo, geoList) {
        QRect  grabVis = geo.intersected( grabRect);
        if ((grabVis.width() >= qMin( minGrabW, size.width())) && (grabVis.height() >= minGrabH))
            return pos;  // Title bar is visible on this screen, keep position

        QRect  winVis = geo.intersected( winRect);
        int  area = winVis.width() * winVis.height();
        if (area > bestArea) {
            bestArea = area;
            bestGeo  = geo;
        }
    }
    if (bestArea == 0)
        bestGeo = primary;

    int  x = Math::rangeLim( pos.x(), bestGeo.left(),
                             qMax( bestGeo.left(), bestGeo.left() + bestGeo.width() - size.width()));
    int  y = Math::rangeLim( pos.y(), bestGeo.top(),
                             qMax( bestGeo.top(), bestGeo.top() + bestGeo.height() - size.height()));
    return QPoint( x, y);
}

}
