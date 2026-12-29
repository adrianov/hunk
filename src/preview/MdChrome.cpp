// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#include "MdView.hpp"

#include <QButtonGroup>
#include <QPushButton>

void MdView::wireSwitch()
{
    m_modes = new QButtonGroup(this);
    m_modes->setExclusive(true);
    m_modes->addButton(m_source, 0);
    m_modes->addButton(m_rendered, 1);
    connect(m_modes, &QButtonGroup::idClicked, this, [this](int id) { choose(id); });
}
