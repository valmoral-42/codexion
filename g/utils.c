/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:05 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/06 17:33:03 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

void	ft_usleep(long time_in_ms)
{
	long	target_time;

	target_time = get_time() + time_in_ms;
	while (get_time() < target_time)
		usleep(100);
}

int	check_stop(t_coder *coder)
{
	int	status;

	pthread_mutex_lock(coder->stop_mutex);
	status = *(coder->stop_flag);
	pthread_mutex_unlock(coder->stop_mutex);
	return (status);
}

void	print_status(t_coder *coder, char *status)
{
	long	time;

	pthread_mutex_lock(coder->print_mutex);
	if (check_stop(coder) == 0)
	{
		time = get_time() - coder->params->start_time;
		printf("%ld %d %s\n", time, coder->id, status);
	}
	pthread_mutex_unlock(coder->print_mutex);
}
